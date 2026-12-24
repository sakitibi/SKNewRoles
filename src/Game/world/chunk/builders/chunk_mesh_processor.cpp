#include "chunk_mesh_processor.h"
#include "block_surface_emitter.h"
#include "stair_coord_hash.h"
#include "../../../../Blocks/block_registry.h"

#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/rendering_device.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <chrono>
#include <thread>

using namespace godot;

bool ChunkMeshProcessor::is_gpu_compute_available() {
    RenderingServer *rs = RenderingServer::get_singleton();
    if (!rs) {
        return false;
    }

    RenderingDevice *rd = rs->create_local_rendering_device();
    if (!rd) {
        return false;
    }

    memdelete(rd);
    return true;
}

template <typename ExtraHashT>
bool ChunkMeshProcessor::try_process_chunk_gpu(
    RenderingDevice *rd,
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    PureChunkData &out_result
) {
    if (!rd || native_categorized.empty()) {
        return false;
    }

    FlatChunkBlockBuffer flat_buffer = FlatChunkBlockBuffer::build_from_categorized<ExtraHashT>(
        native_categorized,
        extra_stair_blocks
    );

    if (flat_buffer.total_blocks == 0) {
        return false;
    }

    (void)out_result;
    return false;
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk_cpu(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    const Vector3i &chunk_origin,
    const std::vector<Vector3i> &neighbor_opaque_positions
) {
    auto start_time = std::chrono::high_resolution_clock::now();

    PureChunkData result;
    if (native_categorized.empty()) return result;

    size_t total_blocks = 0;
    for (const auto &pair : native_categorized) {
        total_blocks += pair.second.size();
    }

    std::unordered_set<Vector3i, Vector3iHash> occupied_blocks;
    std::unordered_set<Vector3i, Vector3iHash> dirt_path_blocks;
    std::unordered_set<Vector3i, Vector3iHash> stair_blocks;
    occupied_blocks.reserve(total_blocks);

    std::vector<ChunkMeshProcessor::BlockTask> tasks;
    tasks.reserve(native_categorized.size());

    for (const auto &pair : native_categorized) {
        bool is_dirt_path = ChunkMeshProcessor::is_dirt_path_id(pair.first);
        bool is_stair = ChunkMeshProcessor::is_stair_id(pair.first);
        if (is_dirt_path) dirt_path_blocks.reserve(dirt_path_blocks.size() + pair.second.size());
        if (is_stair) stair_blocks.reserve(stair_blocks.size() + pair.second.size());

        for (const Vector3 &pos : pair.second) {
            Vector3i grid_pos = ChunkMeshProcessor::to_grid_pos(pos);
            grid_pos.x += chunk_origin.x;
            grid_pos.z += chunk_origin.z;
            occupied_blocks.insert(grid_pos);
            if (is_dirt_path) dirt_path_blocks.insert(grid_pos);
            if (is_stair) stair_blocks.insert(grid_pos);
        }
        tasks.push_back({&pair.first, &pair.second});
    }

    if (extra_stair_blocks != nullptr && !extra_stair_blocks->empty()) {
        stair_blocks.reserve(stair_blocks.size() + extra_stair_blocks->size());
        for (const Vector3i &extra_pos : *extra_stair_blocks) {
            stair_blocks.insert(Vector3i(
                chunk_origin.x + extra_pos.x,
                chunk_origin.y + extra_pos.y,
                chunk_origin.z + extra_pos.z
            ));
        }
    }
    occupied_blocks.reserve(total_blocks + neighbor_opaque_positions.size());
    for (const Vector3i &pos : neighbor_opaque_positions) {
        occupied_blocks.insert(pos);
    }

    std::sort(tasks.begin(), tasks.end(), [](const auto &a, const auto &b) {
        return a.positions->size() > b.positions->size();
    });

    int min_x = 0, max_x = 15;
    int min_y = -64, max_y = 320;
    int min_z = 0, max_z = 15;
    bool has_any_block = false;

    for (const Vector3i &p : occupied_blocks) {
        if (!has_any_block) {
            min_x = max_x = p.x;
            min_y = max_y = p.y;
            min_z = max_z = p.z;
            has_any_block = true;
        } else {
            min_x = std::min(min_x, p.x);
            max_x = std::max(max_x, p.x);
            min_y = std::min(min_y, p.y);
            max_y = std::max(max_y, p.y);
            min_z = std::min(min_z, p.z);
            max_z = std::max(max_z, p.z);
        }
    }

    SkylightGrid skylight_grid;
    if (has_any_block) {
        skylight_grid.set_bounds(
            Vector3i(min_x, -64, min_z),
            Vector3i(max_x, 320, max_z)
        );
    }
    skylight_grid.recompute([&occupied_blocks, &dirt_path_blocks, &stair_blocks](const Vector3i &pos) {
        return occupied_blocks.find(pos) != occupied_blocks.end() &&
               dirt_path_blocks.find(pos) == dirt_path_blocks.end() &&
               stair_blocks.find(pos) == stair_blocks.end();
    });

    const SkylightGrid *grid_ptr = &skylight_grid;

    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();
    std::vector<std::vector<PureSurfaceData>> task_outputs(tasks.size());

    uint32_t hardware_threads = std::thread::hardware_concurrency();
    uint32_t num_threads = hardware_threads == 0 ? 4 : hardware_threads;
    size_t range_size = (tasks.size() + num_threads - 1) / num_threads;
    if (range_size < 1) range_size = 1;

    {
        std::vector<std::jthread> threads;
        threads.reserve(num_threads);

        for (size_t i = 0; i < tasks.size(); i += range_size) {
            size_t end_idx = std::min(i + range_size, tasks.size());

            threads.emplace_back([i, end_idx, &tasks, &task_outputs, &occupied_blocks, &dirt_path_blocks, &stair_blocks, &registry_map, grid_ptr, chunk_origin]() {
                for (size_t t = i; t < end_idx; ++t) {
                    task_outputs[t] = BlockSurfaceEmitter::build_block_surfaces(
                        *tasks[t].block_id,
                        *tasks[t].positions,
                        registry_map,
                        occupied_blocks,
                        dirt_path_blocks,
                        stair_blocks,
                        grid_ptr,
                        chunk_origin
                    );
                }
            });
        }
    }

    result.block_surfaces.reserve(tasks.size());
    for (size_t t = 0; t < tasks.size(); ++t) {
        if (!task_outputs[t].empty()) {
            result.block_surfaces.emplace(*tasks[t].block_id, std::move(task_outputs[t]));
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    UtilityFunctions::print(vformat("Chunk build new time (CPU Parallel): %d ms", (int)duration_ms));

    return result;
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk_impl(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    const Vector3i &chunk_origin,
    const std::vector<Vector3i> &neighbor_opaque_positions
) {
    PureChunkData result;
    if (native_categorized.empty()) return result;

    if (neighbor_opaque_positions.empty() && is_gpu_compute_available()) {
        UtilityFunctions::print(vformat("[ChunkMeshProcessor] mesh generate using GPU."));
        RenderingServer *rs = RenderingServer::get_singleton();
        RenderingDevice *rd = rs ? rs->create_local_rendering_device() : nullptr;
        if (rd) {
            bool gpu_ok = try_process_chunk_gpu<ExtraHashT>(rd, native_categorized, extra_stair_blocks, result);
            memdelete(rd);
            if (gpu_ok) {
                return result;
            }
        }
    }

    UtilityFunctions::print(vformat("[ChunkMeshProcessor] mesh generate using CPU."));
    return process_chunk_cpu<ExtraHashT>(native_categorized, extra_stair_blocks, chunk_origin, neighbor_opaque_positions);
}

Vector3i ChunkMeshProcessor::to_grid_pos(const Vector3 &v) {
    return Vector3i(
        static_cast<int>(std::round(v.x)),
        static_cast<int>(std::round(v.y)),
        static_cast<int>(std::round(v.z))
    );
}

bool ChunkMeshProcessor::is_dirt_path_id(const std::string &block_id) {
    return block_id == "minecraft:dirt_path" ||
        block_id.find("dirt_path") != std::string::npos ||
        block_id.find("DirtPath") != std::string::npos;
}

bool ChunkMeshProcessor::is_stair_id(const std::string &block_id) {
    for (size_t i = 0; i + 4 < block_id.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(block_id[i])) == 's' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 1])) == 't' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 2])) == 'a' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 3])) == 'i' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 4])) == 'r') {
            return true;
        }
    }
    return false;
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> &extra_stair_blocks,
    const Vector3i &chunk_origin,
    const std::vector<Vector3i> &neighbor_opaque_positions
) {
    return ChunkMeshProcessor::process_chunk_impl<ExtraHashT>(
        native_categorized, &extra_stair_blocks, chunk_origin, neighbor_opaque_positions);
}

template PureChunkData ChunkMeshProcessor::process_chunk<Vector3iHash>(
    const std::unordered_map<std::string, std::vector<Vector3>> &,
    const std::unordered_set<Vector3i, Vector3iHash> &,
    const Vector3i &,
    const std::vector<Vector3i> &
);