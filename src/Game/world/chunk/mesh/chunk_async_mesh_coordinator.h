#pragma once

#include "../edit/chunk_block_editor.h"
#include "chunk_mesh_builder.h"
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <memory>
#include <mutex>

namespace godot {
    class ChunkAsyncMeshCoordinator {
        public:
            static void request_rebuild(
                Node *owner_node,
                const char *worker_method_name,
                HashMap<Vector2i, Node3D *> &loaded_chunks,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                float chunk_size,
                const Vector2i &coord,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex
            );

            static void run_background_build(
                Node *owner_node,
                const char *done_method_name,
                Variant p_userdata
            );

            static void apply_completed_build(
                Node *owner_node,
                HashMap<Vector2i, Node3D *> &loaded_chunks,
                Variant p_userdata
            );
    };
}