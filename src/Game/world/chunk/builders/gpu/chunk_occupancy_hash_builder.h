#pragma once

#include "flat_chunk_buffer.h"
#include <cstdint>
#include <vector>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/vector3i.hpp>

namespace godot {
    class ChunkOccupancyHashBuilder {
        public:
            static bool build(
                const FlatChunkBlockBuffer &flat,
                const std::vector<Vector3i> &neighbor_opaque_positions,
                const Vector3i &chunk_origin,
                PackedByteArray &out_hash,
                uint32_t &out_capacity
            );
        };
}