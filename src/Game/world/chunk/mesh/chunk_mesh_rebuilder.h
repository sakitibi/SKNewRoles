#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include "chunk_mesh_builder.h"
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace godot {
    struct ChunkMeshRebuildTaskData {
        Vector2i chunk_coord;
        float chunk_size = 16.0f;
        Vector3i chunk_origin;
        HashMap<String, Vector<Vector3>> positions_snapshot;
        std::vector<Vector3i> neighbor_opaque_positions;
        uint8_t loaded_neighbor_mask = 0u;
        std::shared_ptr<SharedWorldStairSet> world_stair_blocks;
        std::shared_ptr<std::mutex> stair_mutex;
        PureChunkData built_data;
        bool has_built_data = false;
    };

    class ChunkMeshRebuilder {
        public:
            static void rebuild_chunk_mesh(
                HashMap<Vector2i, Node3D*> &loaded_chunks,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                float chunk_size,
                const Vector2i &chunk_coord,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks = nullptr,
                const std::shared_ptr<std::mutex> &stair_mutex = nullptr
            );

            static ChunkMeshRebuildTaskData *create_task_data(
                const HashMap<Vector2i, Node3D*> &loaded_chunks,
                const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                float chunk_size,
                const Vector2i &chunk_coord,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks = nullptr,
                const std::shared_ptr<std::mutex> &stair_mutex = nullptr
            );

            static void build_mesh_data_background(ChunkMeshRebuildTaskData *task_data);

            static void apply_rebuilt_mesh_to_scene(
                HashMap<Vector2i, Node3D*> &loaded_chunks,
                ChunkMeshRebuildTaskData *task_data
            );
    };
}