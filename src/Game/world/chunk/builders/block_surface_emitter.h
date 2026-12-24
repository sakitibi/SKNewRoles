#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include "../../../../Blocks/block_mesh_cache.h"
#include "../chunk_mesh_builder.h"
#include "native_surface_layout.h"

namespace godot {
    class SkylightGrid;

    template <typename HashT>
    struct ChunkGridSets {
        const std::unordered_set<Vector3i, HashT> &occupied_blocks;
        const std::unordered_set<Vector3i, HashT> &dirt_path_blocks;
    };

    class BlockSurfaceEmitter {
        public:
            static String resolve_scene_path(
                const std::string &block_id,
                const HashMap<String, String> &registry_map
            );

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

            template <typename HashT>
            static std::vector<PureSurfaceData> build_block_surfaces(
                const std::string &block_id,
                const std::vector<Vector3> &positions,
                const HashMap<String, String> &registry_map,
                const std::unordered_set<Vector3i, HashT> &occupied_blocks,
                const std::unordered_set<Vector3i, HashT> &dirt_path_blocks,
                const std::unordered_set<Vector3i, HashT> &stair_blocks,
                const SkylightGrid *skylight_grid,
                const Vector3i &chunk_origin
            );
    };
}