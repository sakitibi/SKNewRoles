#include "chunk_neighbor_collector.h"
#include "../builders/chunk_mesh_processor.h"
#include "mesh/chunk_mesh_builder.h"

#include <cmath>
#include <cstdlib>
#include <string>

using namespace godot;

std::vector<Vector3i> ChunkNeighborCollector::collect_adjacent_opaque_positions(
    const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    float chunk_size,
    const Vector2i &chunk_coord,
    uint8_t &loaded_neighbor_mask
) {
    std::vector<Vector3i> positions;
    loaded_neighbor_mask = 0u;
    const int size = static_cast<int>(std::floor(chunk_size));
    if (size <= 0) return positions;

    for (const KeyValue<Vector2i, HashMap<String, Vector<Vector3>>> &chunk : chunk_block_data_map) {
        const Vector2i delta = chunk.key - chunk_coord;
        const bool west_or_east = std::abs(delta.x) == 1 && delta.y == 0;
        const bool north_or_south = std::abs(delta.y) == 1 && delta.x == 0;
        if (!west_or_east && !north_or_south) continue;
        if (delta.x < 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_WEST;
        if (delta.x > 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_EAST;
        if (delta.y < 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_NORTH;
        if (delta.y > 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_SOUTH;

        const int origin_x = static_cast<int>(std::floor(chunk.key.x * chunk_size));
        const int origin_z = static_cast<int>(std::floor(chunk.key.y * chunk_size));
        for (const KeyValue<String, Vector<Vector3>> &type : chunk.value) {
            std::string block_id(type.key.utf8().get_data());
            if (ChunkMeshProcessor::is_stair_id(block_id) ||
                ChunkMeshProcessor::is_dirt_path_id(block_id)) {
                continue;
            }
            for (const Vector3 &pos : type.value) {
                const int local_x = static_cast<int>(std::round(pos.x));
                const int local_z = static_cast<int>(std::round(pos.z));
                positions.emplace_back(
                    origin_x + local_x,
                    static_cast<int>(std::round(pos.y)),
                    origin_z + local_z
                );
            }
        }
    }
    return positions;
}