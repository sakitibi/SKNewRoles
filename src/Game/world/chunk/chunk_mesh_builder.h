#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <memory>
#include <mutex>
#include <unordered_set>
#include <vector>
#include <string>
#include <unordered_map>
#include "../nbt/nbt_types.h"

namespace godot {
    struct Vector3iHash {
        std::size_t operator()(const Vector3i &v) const noexcept {
            std::size_t h1 = static_cast<std::size_t>(v.x) * 73856093u;
            std::size_t h2 = static_cast<std::size_t>(v.y) * 19349663u;
            std::size_t h3 = static_cast<std::size_t>(v.z) * 83492791u;
            return h1 ^ h2 ^ h3;
        }
    };

    using NativeVector3iHash = Vector3iHash;
    using SharedWorldStairSet = std::unordered_set<Vector3i, Vector3iHash>;

    struct PureSurfaceData {
        Ref<Material> material;
        std::vector<Vector3> vertices;
        std::vector<Vector3> normals;
        std::vector<Vector2> uvs;
        std::vector<int32_t> indices;
        int vertex_count = 0;
    };

    struct PureChunkData {
        std::unordered_map<std::string, std::vector<PureSurfaceData>> block_surfaces;
        PackedVector3Array collision_faces;
    };

    class ChunkMeshBuilder : public Object {
        GDCLASS(ChunkMeshBuilder, Object)
        
        protected:
            static void _bind_methods();

        public:
            ChunkMeshBuilder();
            ~ChunkMeshBuilder();

            static HashMap<String, Vector<Vector3>> parse_chunk_positions(
                const Dictionary &chunk_data,
                int min_section_y = -4,
                int max_section_y = 19
            );

            static std::unordered_map<Vector3i, std::string, Vector3iHash> parse_chunk_biomes(
                const NBTCompound &chunk_nbt,
                int min_section_y = -4,
                int max_section_y = 19
            );

            static PureChunkData build_chunk_data_async(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex
            );

            static void apply_chunk_data_to_node(Node3D *parent_node, const PureChunkData &built_data);
    };
}