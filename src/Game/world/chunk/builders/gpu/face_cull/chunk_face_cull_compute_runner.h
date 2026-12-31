#pragma once

#include "chunk_face_cull_buffer_set.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/string.hpp>
#include <cstdint>

namespace godot {
    class ChunkFaceCullComputeRunner {
        public:
            struct ReadbackResult {
                uint32_t vertex_count = 0u;
                uint32_t index_count = 0u;
                PackedByteArray vertex_bytes;
                PackedByteArray index_bytes;
            };

            static bool run_and_readback(
                RenderingDevice *rd,
                const String &shader_res_path,
                const ChunkFaceCullBufferSet &buffers,
                const ChunkFaceCullBufferSet::Limits &limits,
                uint32_t total_blocks,
                uint32_t type_flags_count,
                uint32_t skylight_count,
                uint32_t occupancy_capacity,
                ReadbackResult &out_result,
                const RID &cached_pipeline = RID()
            );
    };
}