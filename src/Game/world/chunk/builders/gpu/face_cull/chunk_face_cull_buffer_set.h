#pragma once

#include "../flat_chunk_buffer.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <cstdint>

namespace godot {
    class ChunkFaceCullBufferSet {
        public:
            struct Limits {
                uint32_t max_vertices = 0u;
                uint32_t max_indices = 0u;
                uint64_t v_buf_bytes = 0u;
                uint64_t i_buf_bytes = 0u;
            };

            static bool compute_limits(uint32_t total_blocks, Limits &out_limits);

            bool build(
                RenderingDevice *rd,
                const RID &shader,
                const FlatChunkBlockBuffer &flat,
                const PackedByteArray &occupancy_hash,
                const PackedFloat32Array &skylight_values,
                const Limits &limits
            );

            void destroy(RenderingDevice *rd);

            bool is_valid() const noexcept {
                return buf_coords.is_valid() && buf_flags.is_valid() && buf_counters.is_valid() &&
                       buf_vertices.is_valid() && buf_indices.is_valid() && buf_occupancy.is_valid() &&
                       buf_skylight.is_valid() && uniform_set.is_valid();
            }

            RID buf_coords;
            RID buf_flags;
            RID buf_counters;
            RID buf_vertices;
            RID buf_indices;
            RID buf_occupancy;
            RID buf_skylight;
            RID uniform_set;
    };
}