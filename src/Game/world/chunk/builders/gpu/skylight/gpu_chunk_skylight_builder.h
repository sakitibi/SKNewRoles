#pragma once

#include "../flat_chunk_buffer.h"
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <vector>

namespace godot {
    class GpuChunkSkylightBuilder {
        public:
            static PackedFloat32Array build_block_skylight_values(
                const FlatChunkBlockBuffer &flat,
                const std::vector<Vector3i> &extra_opaque_positions,
                const Vector3i &chunk_origin
            );
    };
}