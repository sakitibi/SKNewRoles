#include "chunk_mesh_cpu_builder.h"
#include "gpu/processing/native_block_classifier.h"
#include "surfaces/block_surface_emitter.h"
#include "stairs/stair_coord_hash.h"
#include "surfaces/native_surface_layout.h"
#include "../../cycle/skylight/skylight_grid.h"
#include "../../../../Blocks/block_registry.h"
#include "../mesh/mesh_process_timer.h"

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <chrono>
#include <thread>

using namespace godot;

namespace {
    using NativePositionSet =
        std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash>;
}

template <typename ExtraHashT>
PureChunkData ChunkMeshCpuBuilder::build(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask
) {
    MeshProcessTimer timer("[ChunkMeshCpuBuilder] build");
    const auto start_time = std::chrono::steady_clock::now();

    PureChunkData result;
    if (native_categorized.empty()) {
        return result;
    }

    std::size_t total_blocks = 0;
    for (const auto &pair : native_categorized) {
        total_blocks += pair.second.size();
    }

    const std::size_t extra_stair_count =
        (extra_stair_blocks != nullptr) ? extra_stair_blocks->size() : 0;
    const std::size_t estimated_cells =
        total_blocks + neighbor_opaque_positions.size() + extra_stair_count;

    std::unordered_map<native_lighting::NativeGridPos, uint8_t, native_lighting::NativeGridPosHash> cell_flags;
    cell_flags.reserve(estimated_cells);

    NativePositionSet native_occupied_blocks;
    native_occupied_blocks.reserve(estimated_cells);

    NativePositionSet native_dirt_path_blocks;
    NativePositionSet native_stair_blocks;
    if (extra_stair_count > 0) {
        native_stair_blocks.reserve(extra_stair_count);
    }

    std::vector<BlockTask> tasks;
    tasks.reserve(native_categorized.size());

    int min_x = 0, max_x = 15;
    int min_y = 0, max_y = 15;
    int min_z = 0, max_z = 15;
    bool has_any_block = false;

    auto update_bounds = [&](int x, int y, int z) {
        if (!has_any_block) {
            min_x = max_x = x;
            min_y = max_y = y;
            min_z = max_z = z;
            has_any_block = true;
        } else {
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (y < min_y) min_y = y;
            if (y > max_y) max_y = y;
            if (z < min_z) min_z = z;
            if (z > max_z) max_z = z;
        }
    };

    for (const auto &pair : native_categorized) {
        if (pair.second.empty()) {
            continue;
        }

        const uint8_t type_flag = native_mesh::NativeBlockClassifier::classify_block_flags(pair.first);
        const bool is_dirt_path = (type_flag & native_mesh::CELL_DIRT_PATH) != 0;
        const bool is_stair = (type_flag & native_mesh::CELL_STAIR) != 0;

        for (const Vector3 &pos : pair.second) {
            const int gx = native_mesh::NativeBlockClassifier::round_float_to_i32(pos.x) + chunk_origin.x;
            const int gy = native_mesh::NativeBlockClassifier::round_float_to_i32(pos.y);
            const int gz = native_mesh::NativeBlockClassifier::round_float_to_i32(pos.z) + chunk_origin.z;

            native_lighting::NativeGridPos npos{gx, gy, gz};
            cell_flags[npos] |= type_flag;
            native_occupied_blocks.insert(npos);
            if (is_dirt_path) {
                native_dirt_path_blocks.insert(npos);
            }
            if (is_stair) {
                native_stair_blocks.insert(npos);
            }
            update_bounds(gx, gy, gz);
        }
        tasks.push_back(BlockTask{&pair.first, &pair.second});
    }

    if (extra_stair_blocks != nullptr && !extra_stair_blocks->empty()) {
        for (const Vector3i &extra_pos : *extra_stair_blocks) {
            const int px = chunk_origin.x + extra_pos.x;
            const int py = chunk_origin.y + extra_pos.y;
            const int pz = chunk_origin.z + extra_pos.z;

            native_lighting::NativeGridPos npos{px, py, pz};
            cell_flags[npos] |= native_mesh::CELL_STAIR;
            native_stair_blocks.insert(npos);
            update_bounds(px, py, pz);
        }
    }

    for (const Vector3i &pos : neighbor_opaque_positions) {
        native_lighting::NativeGridPos npos{pos.x, pos.y, pos.z};
        cell_flags[npos] |= native_mesh::CELL_OCCUPIED;
        native_occupied_blocks.insert(npos);
        update_bounds(pos.x, pos.y, pos.z);
    }

    std::sort(tasks.begin(), tasks.end(), [](const BlockTask &a, const BlockTask &b) {
        return a.positions->size() > b.positions->size();
    });

    SkylightGrid skylight_grid;
    if (has_any_block) {
        constexpr int SKY_LIGHT_MARGIN = SkylightGrid::MAX_LIGHT_LEVEL;
        skylight_grid.set_bounds(
            Vector3i(min_x, std::max(-64, min_y - SKY_LIGHT_MARGIN), min_z),
            Vector3i(max_x, std::min(320, max_y + SKY_LIGHT_MARGIN), max_z)
        );
    }

    const auto lighting_start = std::chrono::steady_clock::now();
    skylight_grid.recompute([&cell_flags](const Vector3i &pos) -> bool {
        const native_lighting::NativeGridPos npos{pos.x, pos.y, pos.z};
        const auto it = cell_flags.find(npos);
        if (it == cell_flags.end()) {
            return false;
        }
        return native_mesh::NativeBlockClassifier::is_flags_opaque(it->second);
    });
    const auto lighting_end = std::chrono::steady_clock::now();

    const SkylightGrid *grid_ptr = &skylight_grid;
    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();
    std::vector<std::vector<PureSurfaceData>> task_outputs(tasks.size());
    const auto surfaces_start = std::chrono::steady_clock::now();

    auto run_task_range = [&](std::size_t begin_idx, std::size_t end_idx) {
        for (std::size_t t = begin_idx; t < end_idx; ++t) {
            task_outputs[t] = BlockSurfaceEmitter::build_block_surfaces(
                *tasks[t].block_id,
                *tasks[t].positions,
                registry_map,
                native_occupied_blocks,
                native_dirt_path_blocks,
                native_stair_blocks,
                grid_ptr,
                chunk_origin,
                chunk_size,
                loaded_neighbor_mask
            );
        }
    };

    constexpr std::size_t PARALLEL_BLOCK_THRESHOLD = 4096;
    const uint32_t hardware_threads = std::thread::hardware_concurrency();
    const uint32_t num_threads = hardware_threads == 0 ? 4 : hardware_threads;

    if (tasks.size() <= 1 || total_blocks < PARALLEL_BLOCK_THRESHOLD || num_threads <= 1) {
        run_task_range(0, tasks.size());
    } else {
        const std::size_t active_threads = std::min<std::size_t>(num_threads, tasks.size());
        std::size_t range_size = (tasks.size() + active_threads - 1) / active_threads;
        if (range_size < 1) {
            range_size = 1;
        }

        std::vector<std::jthread> threads;
        threads.reserve(active_threads);

        for (std::size_t i = 0; i < tasks.size(); i += range_size) {
            const std::size_t end_idx = std::min(i + range_size, tasks.size());
            threads.emplace_back([&run_task_range, i, end_idx]() {
                run_task_range(i, end_idx);
            });
        }
    }

    result.block_surfaces.reserve(tasks.size());
    for (std::size_t t = 0; t < tasks.size(); ++t) {
        if (!task_outputs[t].empty()) {
            result.block_surfaces.emplace(*tasks[t].block_id, std::move(task_outputs[t]));
        }
    }

    const auto end_time = std::chrono::steady_clock::now();
    const auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    const auto lighting_ms = std::chrono::duration_cast<std::chrono::milliseconds>(lighting_end - lighting_start).count();
    const auto surfaces_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - surfaces_start).count();

    UtilityFunctions::print(vformat(
        "Chunk build new time (CPU Parallel): %d ms (lighting: %d ms, surfaces: %d ms)",
        static_cast<int>(duration_ms),
        static_cast<int>(lighting_ms),
        static_cast<int>(surfaces_ms)
    ));

    return result;
}

template PureChunkData ChunkMeshCpuBuilder::build<Vector3iHash>(
    const std::unordered_map<std::string, std::vector<Vector3>> &,
    const std::unordered_set<Vector3i, Vector3iHash> *,
    const Vector3i &,
    int,
    const std::vector<Vector3i> &,
    uint8_t
);