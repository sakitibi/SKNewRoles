#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/string.hpp>
#include "../mesh/chunk_mesh_rebuilder.h"
#include <functional>
#include <memory>
#include <mutex>

namespace godot {
    class ChunkBlockEditor : public Object {
        GDCLASS(ChunkBlockEditor, Object)

        protected:
            static void _bind_methods();

        public:
            using RebuildRequestCallback = std::function<void(const Vector2i &)>;

            ChunkBlockEditor();
            ~ChunkBlockEditor();

            static void add_block_at_world_pos(
                HashMap<Vector2i, Node3D*> &loaded_chunks,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                float chunk_size,
                const Vector3 &world_pos,
                const String &block_type,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks = nullptr,
                const std::shared_ptr<std::mutex> &stair_mutex = nullptr,
                const RebuildRequestCallback &on_request_async_rebuild = nullptr
            );

            static void rebuild_chunk_mesh(
                HashMap<Vector2i, Node3D*> &loaded_chunks,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                float chunk_size,
                const Vector2i &chunk_coord,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks = nullptr,
                const std::shared_ptr<std::mutex> &stair_mutex = nullptr
            );

            static ChunkMeshRebuildTaskData *create_mesh_rebuild_task_data(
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