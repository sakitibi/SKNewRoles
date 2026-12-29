#include "chunk_occupancy_hash_builder.h"

#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <limits>

using namespace godot;

namespace {
    uint32_t hash_grid_pos(int x, int y, int z) noexcept {
        return (static_cast<uint32_t>(x) * 73856093u) ^
               (static_cast<uint32_t>(y) * 19349663u) ^
               (static_cast<uint32_t>(z) * 83492791u);
    }

    bool to_local_i32(int world_coord, int origin_coord, int &out_local) noexcept {
        const int64_t diff = static_cast<int64_t>(world_coord) - static_cast<int64_t>(origin_coord);
        if (diff < static_cast<int64_t>(std::numeric_limits<int32_t>::min()) ||
            diff > static_cast<int64_t>(std::numeric_limits<int32_t>::max())) {
            return false;
        }
        out_local = static_cast<int>(diff);
        return true;
    }
}

bool ChunkOccupancyHashBuilder::build(
    const FlatChunkBlockBuffer &flat,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    const Vector3i &chunk_origin,
    PackedByteArray &out_hash,
    uint32_t &out_capacity
) {
    if (flat.total_blocks == 0) {
        return false;
    }

    const uint64_t total_entries =
        static_cast<uint64_t>(flat.total_blocks) + static_cast<uint64_t>(neighbor_opaque_positions.size());
    if (total_entries > static_cast<uint64_t>(std::numeric_limits<int32_t>::max() / 8)) {
        UtilityFunctions::push_warning(
            vformat(
                "[ChunkOccupancyHashBuilder] Occupancy hash entry count too large: total_entries=%d, origin=(%d, %d, %d)",
                static_cast<int64_t>(total_entries),
                chunk_origin.x,
                chunk_origin.y,
                chunk_origin.z
            )
        );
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

    if (capacity > static_cast<uint32_t>(std::numeric_limits<int>::max() / 4)) {
        return false;
    }

    PackedInt32Array cells;
    cells.resize(static_cast<int>(capacity * 4u));
    cells.fill(0);
    int *cell_data = cells.ptrw();

    auto insert_position = [&](int x, int y, int z) -> bool {
        uint32_t slot = hash_grid_pos(x, y, z) & (capacity - 1u);
        uint32_t steps = 0u;

        while (cell_data[slot * 4u + 3u] != 0) {
            if (cell_data[slot * 4u] == x &&
                cell_data[slot * 4u + 1u] == y &&
                cell_data[slot * 4u + 2u] == z) {
                return true;
            }
            slot = (slot + 1u) & (capacity - 1u);
            ++steps;
            if (steps >= capacity) {
                return false;
            }
        }

        cell_data[slot * 4u] = x;
        cell_data[slot * 4u + 1u] = y;
        cell_data[slot * 4u + 2u] = z;
        cell_data[slot * 4u + 3u] = 1;
        return true;
    };

    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        if (!insert_position(
                flat.grid_coords_xyz[i * 3u],
                flat.grid_coords_xyz[i * 3u + 1u],
                flat.grid_coords_xyz[i * 3u + 2u]
            )) {
            UtilityFunctions::push_warning(
                vformat(
                    "[ChunkOccupancyHashBuilder] Failed inserting local block into occupancy hash at origin=(%d, %d, %d) capacity=%d",
                    chunk_origin.x,
                    chunk_origin.y,
                    chunk_origin.z,
                    static_cast<int64_t>(capacity)
                )
            );
            return false;
        }
    }

    for (const Vector3i &pos : neighbor_opaque_positions) {
        int lx = 0;
        int ly = 0;
        int lz = 0;
        if (!to_local_i32(pos.x, chunk_origin.x, lx) ||
            !to_local_i32(pos.y, chunk_origin.y, ly) ||
            !to_local_i32(pos.z, chunk_origin.z, lz)) {
            UtilityFunctions::push_warning(
                vformat(
                    "[ChunkOccupancyHashBuilder] Neighbor opaque position out of int32 local range: pos=(%d, %d, %d), origin=(%d, %d, %d)",
                    pos.x,
                    pos.y,
                    pos.z,
                    chunk_origin.x,
                    chunk_origin.y,
                    chunk_origin.z
                )
            );
            return false;
        }

        if (!insert_position(lx, ly, lz)) {
            UtilityFunctions::push_warning(
                vformat(
                    "[ChunkOccupancyHashBuilder] Failed inserting neighbor block into occupancy hash at origin=(%d, %d, %d) capacity=%d",
                    chunk_origin.x,
                    chunk_origin.y,
                    chunk_origin.z,
                    static_cast<int64_t>(capacity)
                )
            );
            return false;
        }
    }

    out_hash = cells.to_byte_array();
    out_capacity = capacity;
    return !out_hash.is_empty();
}