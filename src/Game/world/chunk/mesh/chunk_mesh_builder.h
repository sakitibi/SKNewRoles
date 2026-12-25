#pragma once

#include "chunk_mesh_types.h"
#include "../../nbt/nbt_types.h"
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace godot {
    class ChunkMeshBuilder : public Object {
        GDCLASS(ChunkMeshBuilder, Object)
        protected:
            static void _bind_methods();

        public:
            ChunkMeshBuilder();
            ~ChunkMeshBuilder();

            static bool is_gpu_compute_available();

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
                const std::shared_ptr<std::mutex> &stair_mutex,
                const std::vector<Vector3i> &neighbor_opaque_positions = {},
                uint8_t loaded_neighbor_mask = 0u,
                bool include_collision = true
            );

            static PureChunkData build_chunk_data_cpu(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex,
                const std::vector<Vector3i> &neighbor_opaque_positions = {},
                uint8_t loaded_neighbor_mask = 0u,
                bool include_collision = true
            );

            static void apply_chunk_data_to_node(Node3D *parent_node, const PureChunkData &built_data);
    };
}