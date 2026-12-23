#pragma once

#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <cstdint>
#include <vector>

namespace godot {
    class ChunkFaceCullMeshUnpacker {
        public:
            static bool unpack(
                const PackedByteArray &vertex_bytes,
                const PackedByteArray &index_bytes,
                uint32_t vertex_count,
                uint32_t index_count,
                std::vector<Vector3> &out_vertices,
                std::vector<Vector3> &out_normals,
                std::vector<Vector2> &out_uvs,
                std::vector<Color> &out_colors,
                std::vector<int32_t> &out_indices,
                std::vector<uint32_t> &out_type_ids,
                std::vector<uint32_t> &out_face_indices
            );
    };
}