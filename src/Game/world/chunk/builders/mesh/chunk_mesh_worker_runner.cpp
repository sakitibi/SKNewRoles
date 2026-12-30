#include "chunk_mesh_worker_runner.h"
#include "../gpu/processing/native_block_classifier.h"
#include "../surfaces/block_surface_emitter.h"
#include "../stairs/stair_coord_hash.h"
#include "../surfaces/native_surface_layout.h"
#include "../../../cycle/skylight/skylight_grid.h"
#include "../../../../../Blocks/block_registry.h"
#include "../../mesh/mesh_process_timer.h"

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace godot;

namespace {
    using NativePositionSet =
        std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash>;

    struct SurfaceTaskItem {
        const std::string *block_id;
        const std::vector<Vector3> *positions;
    };
}

ChunkMeshWorkerRunner::ChunkMeshWorkerRunner(ChunkBuildQueue &queue)
    : queue_(queue) {}

ChunkMeshWorkerRunner::~ChunkMeshWorkerRunner() {
    stop();
}

void ChunkMeshWorkerRunner::start(uint32_t worker_count) {
    if (running_.exchange(true)) {
        return;
    }

    uint32_t count = worker_count;
    if (count == 0) {
        const uint32_t hw = std::thread::hardware_concurrency();
        count = (hw > 2) ? (hw - 1) : 1;
    }

    workers_.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        workers_.emplace_back([this]() {
            worker_loop();
        });
    }
}

void ChunkMeshWorkerRunner::stop() {
    if (!running_.exchange(false)) {
        return;
    }
    queue_.shutdown();
    for (auto &t : workers_) {
        if (t.joinable()) {
            t.join();
        }
    }
    workers_.clear();
}

void ChunkMeshWorkerRunner::worker_loop() {
    ChunkBuildJob job;
    while (running_.load() && queue_.pop_job(job)) {
        process_job(job);
    }
}

void ChunkMeshWorkerRunner::process_job(ChunkBuildJob &job) {
    PureChunkData result;
    if (job.native_categorized.empty()) {
        queue_.push_result(ChunkBuildResult{job.chunk_coord, std::move(result)});
        return;
    }
    MeshProcessTimer timer("[ChunkMeshWorkerRunner] process_job");

    MeshProcessTimer block_index_timer("[ChunkMeshWorkerRunner] block indexing");
    std::size_t total_blocks = 0;
    for (const auto &pair : job.native_categorized) {
        total_blocks += pair.second.size();
    }

    const std::size_t estimated_cells =
        total_blocks + job.neighbor_opaque_positions.size() + job.extra_stair_blocks.size();

    std::unordered_map<native_lighting::NativeGridPos, uint8_t, native_lighting::NativeGridPosHash> cell_flags;
    cell_flags.reserve(estimated_cells);

    NativePositionSet native_occupied_blocks;
    native_occupied_blocks.reserve(estimated_cells);

    NativePositionSet native_dirt_path_blocks;
    NativePositionSet native_stair_blocks;
    if (!job.extra_stair_blocks.empty()) {
        native_stair_blocks.reserve(job.extra_stair_blocks.size());
    }

    std::vector<SurfaceTaskItem> tasks;
    tasks.reserve(job.native_categorized.size());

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

    for (const auto &pair : job.native_categorized) {
        if (pair.second.empty()) {
            continue;
        }

        const uint8_t type_flag = native_mesh::NativeBlockClassifier::classify_block_flags(pair.first);
        const bool is_dirt_path = (type_flag & native_mesh::CELL_DIRT_PATH) != 0;
        const bool is_stair = (type_flag & native_mesh::CELL_STAIR) != 0;

        for (const Vector3 &pos : pair.second) {
            const int gx = native_mesh::NativeBlockClassifier::round_float_to_i32(pos.x) + job.chunk_origin.x;
            const int gy = native_mesh::NativeBlockClassifier::round_float_to_i32(pos.y);
            const int gz = native_mesh::NativeBlockClassifier::round_float_to_i32(pos.z) + job.chunk_origin.z;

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
        tasks.push_back(SurfaceTaskItem{&pair.first, &pair.second});
    }

    for (const Vector3i &extra_pos : job.extra_stair_blocks) {
        const int px = job.chunk_origin.x + extra_pos.x;
        const int py = job.chunk_origin.y + extra_pos.y;
        const int pz = job.chunk_origin.z + extra_pos.z;

        native_lighting::NativeGridPos npos{px, py, pz};
        cell_flags[npos] |= native_mesh::CELL_STAIR;
        native_stair_blocks.insert(npos);
        update_bounds(px, py, pz);
    }

    for (const Vector3i &pos : job.neighbor_opaque_positions) {
        native_lighting::NativeGridPos npos{pos.x, pos.y, pos.z};
        cell_flags[npos] |= native_mesh::CELL_OCCUPIED;
        native_occupied_blocks.insert(npos);
        update_bounds(pos.x, pos.y, pos.z);
    }

    std::sort(tasks.begin(), tasks.end(), [](const SurfaceTaskItem &a, const SurfaceTaskItem &b) {
        return a.positions->size() > b.positions->size();
    });
    block_index_timer.finish();

    SkylightGrid skylight_grid;
    if (has_any_block) {
        constexpr int SKY_LIGHT_MARGIN = SkylightGrid::MAX_LIGHT_LEVEL;
        skylight_grid.set_bounds(
            Vector3i(min_x, std::max(-64, min_y - SKY_LIGHT_MARGIN), min_z),
            Vector3i(max_x, std::min(320, max_y + SKY_LIGHT_MARGIN), max_z)
        );
    }

    MeshProcessTimer skylight_timer("[ChunkMeshWorkerRunner] skylight recompute");
    skylight_grid.recompute([&cell_flags](const Vector3i &pos) -> bool {
        const native_lighting::NativeGridPos npos{pos.x, pos.y, pos.z};
        const auto it = cell_flags.find(npos);
        if (it == cell_flags.end()) {
            return false;
        }
        return native_mesh::NativeBlockClassifier::is_flags_opaque(it->second);
    });
    skylight_timer.finish();

    const SkylightGrid *grid_ptr = &skylight_grid;
    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();
    std::vector<std::vector<PureSurfaceData>> task_outputs(tasks.size());
    MeshProcessTimer surface_timer("[ChunkMeshWorkerRunner] surface generation");

    auto run_range = [&](std::size_t begin_idx, std::size_t end_idx) {
        for (std::size_t t = begin_idx; t < end_idx; ++t) {
            task_outputs[t] = BlockSurfaceEmitter::build_block_surfaces(
                *tasks[t].block_id,
                *tasks[t].positions,
                registry_map,
                native_occupied_blocks,
                native_dirt_path_blocks,
                native_stair_blocks,
                grid_ptr,
                job.chunk_origin,
                job.chunk_size,
                job.loaded_neighbor_mask
            );
        }
    };

    constexpr std::size_t PARALLEL_BLOCK_THRESHOLD = 4096;
    const uint32_t hw = std::thread::hardware_concurrency();
    const std::size_t max_sub_threads = (hw > 2) ? static_cast<std::size_t>(hw / 2) : 1;

    if (tasks.size() <= 1 || total_blocks < PARALLEL_BLOCK_THRESHOLD || max_sub_threads <= 1) {
        run_range(0, tasks.size());
    } else {
        const std::size_t active_threads = std::min<std::size_t>(max_sub_threads, tasks.size());
        const std::size_t range_size = std::max<std::size_t>(1, (tasks.size() + active_threads - 1) / active_threads);

        std::vector<std::jthread> sub_threads;
        sub_threads.reserve(active_threads);

        for (std::size_t start_idx = 0; start_idx < tasks.size(); start_idx += range_size) {
            const std::size_t end_idx = std::min(tasks.size(), start_idx + range_size);
            sub_threads.emplace_back([&run_range, start_idx, end_idx]() {
                run_range(start_idx, end_idx);
            });
        }
    }

    result.block_surfaces.reserve(tasks.size());
    for (std::size_t t = 0; t < tasks.size(); ++t) {
        if (!task_outputs[t].empty()) {
            result.block_surfaces.emplace(*tasks[t].block_id, std::move(task_outputs[t]));
        }
    }
    surface_timer.finish();

    queue_.push_result(ChunkBuildResult{job.chunk_coord, std::move(result)});
}