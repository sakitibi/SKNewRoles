#pragma once

#include <string>
#include <unordered_set>
#include <vector>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include "../chunk_mesh_builder.h"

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

            template <typename HashT>
            static std::vector<PureSurfaceData> build_block_surfaces(
                const std::string &block_id,
                const std::vector<Vector3> &positions,
                const HashMap<String, String> &registry_map,
                const std::unordered_set<Vector3i, HashT> &occupied_blocks,
                const std::unordered_set<Vector3i, HashT> &dirt_path_blocks,
                const std::unordered_set<Vector3i, HashT> &stair_blocks,
                const SkylightGrid *skylight_grid,
                const Vector3i &chunk_origin,
                int chunk_size,
                uint8_t loaded_neighbor_mask
            );
    };
}