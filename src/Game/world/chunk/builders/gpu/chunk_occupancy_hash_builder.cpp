#include "chunk_occupancy_hash_builder.h"
#include "../processing/native_block_classifier.h"

#include <limits>
#include <godot_cpp/variant/packed_int32_array.hpp>

using namespace godot;

bool ChunkOccupancyHashBuilder::build(
    const FlatChunkBlockBuffer &flat,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    const Vector3i &chunk_origin,
    PackedByteArray &out_hash,
    uint32_t &out_capacity
) {
    const uint64_t total_entries =
        static_cast<uint64_t>(flat.total_blocks) + static_cast<uint64_t>(neighbor_opaque_positions.size());
    if (flat.total_blocks == 0 ||
        total_entries > static_cast<uint64_t>(std::numeric_limits<int32_t>::max() / 8)) {
        return false;
    }

    uint32_t capacity = 1u;
    const uint64_t required_capacity = total_entries * 2u;
    while (static_cast<uint64_t>(capacity) < required_capacity) {
        if (capacity > (std::numeric_limits<uint32_t>::max() >> 1u)) {
            return false;
        }
        capacity <<= 1u;
    }

    if (capacity > static_cast<uint32_t>(std::numeric_limits<int32_t>::max() / 4)) {
        return false;
    }

    PackedInt32Array cells;
    cells.resize(static_cast<int32_t>(capacity * 4u));
    cells.fill(0);
    int32_t *cell_data = cells.ptrw();

    auto insert_position = [&](int32_t x, int32_t y, int32_t z) {
        uint32_t slot = native_mesh::NativeBlockClassifier::hash_grid_pos(x, y, z) & (capacity - 1u);

        while (cell_data[slot * 4u + 3u] != 0 &&
               (cell_data[slot * 4u] != x ||
                cell_data[slot * 4u + 1u] != y ||
                cell_data[slot * 4u + 2u] != z)) {
            slot = (slot + 1u) & (capacity - 1u);
        }

        cell_data[slot * 4u] = x;
        cell_data[slot * 4u + 1u] = y;
        cell_data[slot * 4u + 2u] = z;
        cell_data[slot * 4u + 3u] = 1;
    };

    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        insert_position(
            flat.grid_coords_xyz[i * 3u],
            flat.grid_coords_xyz[i * 3u + 1u],
            flat.grid_coords_xyz[i * 3u + 2u]
        );
    }

    for (const Vector3i &pos : neighbor_opaque_positions) {
        insert_position(
            pos.x - chunk_origin.x,
            pos.y - chunk_origin.y,
            pos.z - chunk_origin.z
        );
    }

    out_hash = cells.to_byte_array();
    out_capacity = capacity;
    return !out_hash.is_empty();
}