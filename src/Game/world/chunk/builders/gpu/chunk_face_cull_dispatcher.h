#pragma once

#include "flat_chunk_buffer.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <cstdint>
#include <vector>

namespace godot {
    class ChunkFaceCullDispatcher {
        public:
            static bool dispatch(
                RenderingDevice *rd,
                const String &shader_res_path,
                const FlatChunkBlockBuffer &flat,
                const PackedByteArray &occupancy_hash,
                uint32_t occupancy_capacity,
                std::vector<Vector3> &out_vertices,
                std::vector<Vector3> &out_normals,
                std::vector<Vector2> &out_uvs,
                std::vector<int32_t> &out_indices,
                std::vector<uint32_t> &out_type_ids,
                std::vector<uint32_t> &out_face_indices
            );
    };
}