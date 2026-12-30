#include "chunk_native_mesh_builder.h"
#include "../builders/mesh/chunk_mesh_builder_new.h"
#include "mesh_process_timer.h"
#include <chrono>

using namespace godot;

StairCoordSet ChunkNativeMeshBuilder::collect_local_neighbor_stairs(
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    MeshProcessTimer collect_timer("[ChunkNativeMeshBuilder] collect_local_neighbor_stairs");
    StairCoordSet local_neighbor_stairs;
    if (!world_stair_blocks || !stair_mutex) {
        return local_neighbor_stairs;
    }

    const int min_x = chunk_origin.x - 1;
    const int max_x = chunk_origin.x + chunk_size;
    const int min_z = chunk_origin.z - 1;
    const int max_z = chunk_origin.z + chunk_size;

    std::lock_guard<std::mutex> lock(*stair_mutex);
    local_neighbor_stairs.reserve(world_stair_blocks->size() / 4 + 16);
    for (const Vector3i &w_pos : *world_stair_blocks) {
        if (w_pos.x < min_x || w_pos.x > max_x) continue;
        if (w_pos.z < min_z || w_pos.z > max_z) continue;

        local_neighbor_stairs.emplace(
            w_pos.x - chunk_origin.x,
            w_pos.y - chunk_origin.y,
            w_pos.z - chunk_origin.z
        );
    }

    return local_neighbor_stairs;
}

PureChunkData ChunkNativeMeshBuilder::build_chunk_data_native(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask,
    bool include_collision,
    int64_t *out_duration_ms
) {
    MeshProcessTimer total_timer("[ChunkNativeMeshBuilder] build_chunk_data_native");
    const auto start_time = std::chrono::steady_clock::now();

    StairCoordSet local_neighbor_stairs = collect_local_neighbor_stairs(
        chunk_origin,
        chunk_size,
        world_stair_blocks,
        stair_mutex
    );

    PureChunkData result = ChunkMeshBuilderNew::build_chunk_data_async(
        categorized_positions,
        local_neighbor_stairs,
        chunk_origin,
        chunk_size,
        neighbor_opaque_positions,
        loaded_neighbor_mask,
        include_collision
    );

    if (out_duration_ms != nullptr) {
        const auto end_time = std::chrono::steady_clock::now();
        *out_duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    }

    return result;
}