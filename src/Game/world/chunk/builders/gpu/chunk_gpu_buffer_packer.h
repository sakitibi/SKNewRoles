#pragma once

#include "flat_chunk_buffer.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <cstdint>
#include <vector>

namespace godot {
    struct GpuRidGuard {
        RenderingDevice *rd = nullptr;
        RID rid;

        GpuRidGuard(RenderingDevice *device, RID handle) : rd(device), rid(handle) {}
        GpuRidGuard(const GpuRidGuard &) = delete;
        GpuRidGuard &operator=(const GpuRidGuard &) = delete;

        ~GpuRidGuard() {
            if (rd && rid.is_valid()) {
                rd->free_rid(rid);
            }
        }
    };

    class ChunkGpuBufferPacker {
        public:
            static PackedByteArray pack_ivec4_blocks(const FlatChunkBlockBuffer &flat);
            static PackedByteArray pack_uint32_array(const std::vector<uint32_t> &src);
    };
}