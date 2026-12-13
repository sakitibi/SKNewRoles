#include "chunk_mesh_processor.h"
#include "block_surface_emitter.h"
#include "stair_coord_hash.h"
#include "../../../../Blocks/block_registry.h"

#include <godot_cpp/variant/utility_functions.hpp>
#include <cctype>
#include <cmath>
#include <chrono>
#include <thread>
#include <mutex>

using namespace godot;

namespace {
    template <typename ExtraHashT>
    PureChunkData process_chunk_impl(
        const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
        const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks
    ) {
        auto start_time = std::chrono::high_resolution_clock::now();

        PureChunkData result;

        std::unordered_set<Vector3i, Vector3iHash> occupied_blocks;
        std::unordered_set<Vector3i, Vector3iHash> dirt_path_blocks;
        std::unordered_set<Vector3i, Vector3iHash> stair_blocks;

        for (const auto &pair : native_categorized) {
            bool is_dirt_path = ChunkMeshProcessor::is_dirt_path_id(pair.first);
            bool is_stair = ChunkMeshProcessor::is_stair_id(pair.first);
            for (const Vector3 &pos : pair.second) {
                Vector3i grid_pos = ChunkMeshProcessor::to_grid_pos(pos);
                occupied_blocks.insert(grid_pos);
                if (is_dirt_path) {
                    dirt_path_blocks.insert(grid_pos);
                }
                if (is_stair) {
                    stair_blocks.insert(grid_pos);
                }
            }
        }

        if (extra_stair_blocks != nullptr) {
            for (const Vector3i &extra_pos : *extra_stair_blocks) {
                stair_blocks.insert(extra_pos);
            }
        }

        const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();

        std::vector<ChunkMeshProcessor::BlockTask> tasks;
        tasks.reserve(native_categorized.size());
        for (const auto &pair : native_categorized) {
            tasks.push_back({pair.first, pair.second});
        }

        std::mutex result_mutex;

        uint32_t hardware_threads = std::thread::hardware_concurrency();
        uint32_t num_threads = hardware_threads == 0 ? 4 : hardware_threads;

        size_t chunk_size = (tasks.size() + num_threads - 1) / num_threads;
        if (chunk_size < 1) chunk_size = 1;

        std::vector<std::jthread> threads;
        threads.reserve(num_threads);

        for (size_t i = 0; i < tasks.size(); i += chunk_size) {
            size_t end_idx = std::min(i + chunk_size, tasks.size());

            threads.emplace_back([i, end_idx, &tasks, &occupied_blocks, &dirt_path_blocks, &stair_blocks, &registry_map, &result, &result_mutex]() {
                std::unordered_map<std::string, std::vector<PureSurfaceData>> local_block_surfaces;

                for (size_t t = i; t < end_idx; ++t) {
                    std::vector<PureSurfaceData> surfaces_list = BlockSurfaceEmitter::build_block_surfaces(
                        tasks[t].block_id,
                        tasks[t].positions,
                        registry_map,
                        occupied_blocks,
                        dirt_path_blocks,
                        stair_blocks
                    );

                    if (!surfaces_list.empty()) {
                        local_block_surfaces[tasks[t].block_id] = std::move(surfaces_list);
                    }
                }

                if (!local_block_surfaces.empty()) {
                    std::lock_guard<std::mutex> lock(result_mutex);
                    for (auto &pair : local_block_surfaces) {
                        result.block_surfaces[pair.first.c_str()] = std::move(pair.second);
                    }
                }
            });
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

        UtilityFunctions::print(vformat("Chunk build new time (Parallel): %d ms", (int)duration_ms));

        return result;
    }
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
    std::string lower = block_id;
    for (char &c : lower) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return lower.find("stair") != std::string::npos;
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> &extra_stair_blocks
) {
    return process_chunk_impl<ExtraHashT>(native_categorized, &extra_stair_blocks);
}

template PureChunkData ChunkMeshProcessor::process_chunk<LocalStairCoordHash>(
    const std::unordered_map<std::string, std::vector<Vector3>> &,
    const std::unordered_set<Vector3i, LocalStairCoordHash> &
);