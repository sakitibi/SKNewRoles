#include "chunk_mesh_cpu_builder.h"
#include "gpu/processing/native_block_classifier.h"
#include "surfaces/block_surface_emitter.h"
#include "stairs/stair_coord_hash.h"
#include "surfaces/native_surface_layout.h"
#include "../../cycle/skylight/skylight_grid.h"
#include "../../../../Blocks/block_registry.h"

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

    template <typename HashT>
    NativePositionSet to_native_position_set(const std::unordered_set<Vector3i, HashT> &positions) {
        NativePositionSet native_positions;
        native_positions.reserve(positions.size());
        for (const Vector3i &position : positions) {
            native_positions.emplace(position.x, position.y, position.z);
        }
        return native_positions;
    }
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
    const auto start_time = std::chrono::high_resolution_clock::now();

    PureChunkData result;
    if (native_categorized.empty()) {
        return result;
    }

    std::size_t total_blocks = 0;
    for (const auto &pair : native_categorized) {
        total_blocks += pair.second.size();
    }

    std::unordered_map<Vector3i, uint8_t, Vector3iHash> cell_flags;
    cell_flags.reserve(total_blocks + neighbor_opaque_positions.size());

    std::unordered_set<Vector3i, Vector3iHash> occupied_blocks;
    std::unordered_set<Vector3i, Vector3iHash> dirt_path_blocks;
    std::unordered_set<Vector3i, Vector3iHash> stair_blocks;
    occupied_blocks.reserve(total_blocks + neighbor_opaque_positions.size());

    std::vector<BlockTask> tasks;
    tasks.reserve(native_categorized.size());

    int min_x = 0, max_x = 15;
    int min_y = 0, max_y = 15;
    int min_z = 0, max_z = 15;
    bool has_any_block = false;

    auto update_bounds = [&](const Vector3i &p) {
        if (!has_any_block) {
            min_x = max_x = p.x;
            min_y = max_y = p.y;
            min_z = max_z = p.z;
            has_any_block = true;
        } else {
            if (p.x < min_x) min_x = p.x;
            if (p.x > max_x) max_x = p.x;
            if (p.y < min_y) min_y = p.y;
            if (p.y > max_y) max_y = p.y;
            if (p.z < min_z) min_z = p.z;
            if (p.z > max_z) max_z = p.z;
        }
    };

    for (const auto &pair : native_categorized) {
        const uint8_t type_flag = native_mesh::NativeBlockClassifier::classify_block_flags(pair.first);
        for (const Vector3 &pos : pair.second) {
            Vector3i grid_pos(
                native_mesh::NativeBlockClassifier::round_float_to_i32(pos.x),
                native_mesh::NativeBlockClassifier::round_float_to_i32(pos.y),
                native_mesh::NativeBlockClassifier::round_float_to_i32(pos.z)
            );
            grid_pos.x += chunk_origin.x;
            grid_pos.z += chunk_origin.z;

            cell_flags[grid_pos] |= type_flag;
            occupied_blocks.insert(grid_pos);
            if (type_flag & native_mesh::CELL_DIRT_PATH) {
                dirt_path_blocks.insert(grid_pos);
            }
            if (type_flag & native_mesh::CELL_STAIR) {
                stair_blocks.insert(grid_pos);
            }
            update_bounds(grid_pos);
        }
        tasks.push_back(BlockTask{&pair.first, &pair.second});
    }

    if (extra_stair_blocks != nullptr && !extra_stair_blocks->empty()) {
        stair_blocks.reserve(stair_blocks.size() + extra_stair_blocks->size());
        for (const Vector3i &extra_pos : *extra_stair_blocks) {
            const Vector3i p(
                chunk_origin.x + extra_pos.x,
                chunk_origin.y + extra_pos.y,
                chunk_origin.z + extra_pos.z
            );
            cell_flags[p] |= native_mesh::CELL_STAIR;
            stair_blocks.insert(p);
            update_bounds(p);
        }
    }

    for (const Vector3i &pos : neighbor_opaque_positions) {
        cell_flags[pos] |= native_mesh::CELL_OCCUPIED;
        occupied_blocks.insert(pos);
        update_bounds(pos);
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

    const auto lighting_start = std::chrono::high_resolution_clock::now();
    skylight_grid.recompute([&cell_flags](const Vector3i &pos) -> bool {
        const auto it = cell_flags.find(pos);
        if (it == cell_flags.end()) {
            return false;
        }
        return native_mesh::NativeBlockClassifier::is_flags_opaque(it->second);
    });
    const auto lighting_end = std::chrono::high_resolution_clock::now();

    const SkylightGrid *grid_ptr = &skylight_grid;
    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();
    const NativePositionSet native_occupied_blocks = to_native_position_set(occupied_blocks);
    const NativePositionSet native_dirt_path_blocks = to_native_position_set(dirt_path_blocks);
    const NativePositionSet native_stair_blocks = to_native_position_set(stair_blocks);
    std::vector<std::vector<PureSurfaceData>> task_outputs(tasks.size());
    const auto surfaces_start = std::chrono::high_resolution_clock::now();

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

    constexpr std::size_t PARALLEL_BLOCK_THRESHOLD = 1024;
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