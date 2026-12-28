#pragma once

#include <unordered_map>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include "../../../../../Blocks/block_mesh_cache.h"
#include "../../mesh/chunk_mesh_types.h"

namespace godot {
    class SurfaceQuadAppender {
        public:
            static Ref<Material> resolve_face_material(
                const BlockMeshData &mesh_data,
                int face_index
            );

            static void append_quad(
                std::unordered_map<Material*, PureSurfaceData> &surface_map,
                const BlockMeshData &mesh_data,
                int face_index,
                const Vector3 v[4],
                const Vector3 &normal,
                const Vector2 uv[4],
                const Color colors[4],
                size_t estimated_faces
            );
    };
}