#pragma once

#include "../../chunk_mesh_types.h"
#include "flat_chunk_buffer.h"
#include <godot_cpp/variant/packed_float32_array.hpp>

namespace godot {
    class GpuChunkSkylightBuilder {
        public:
            static PackedFloat32Array build_block_skylight_values(const FlatChunkBlockBuffer &flat);
    };
}