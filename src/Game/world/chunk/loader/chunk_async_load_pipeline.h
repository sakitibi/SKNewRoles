#pragma once

#include "chunk_loader.h"
#include "chunk_loader_types.h"
#include "../queue/chunk_queue_processor.h"
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <cstdint>
#include <functional>

namespace godot {
    class ChunkAsyncLoadPipeline {
        public:
            using MarkDirtyChunkFn = std::function<void(const Vector2i &)>;

            static void run_load_task(Node *owner_node, const char *on_collision_loaded_method, Variant p_userdata);

            static void handle_collision_loaded(
                Node *owner_node,
                const char *build_mesh_method,
                HashMap<Vector2i, Node3D *> &loaded_chunks,
                HashMap<Vector2i, int64_t> &pending_tasks,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                HashMap<Vector2i, HashMap<Vector3, String>> &chunk_biome_data_map,
                float chunk_size,
                bool &initial_load_started,
                const MarkDirtyChunkFn &mark_dirty_chunk,
                Variant p_userdata
            );

            static void run_build_mesh_task(Node *owner_node, const char *on_mesh_loaded_method, Variant p_userdata);

            static void handle_mesh_loaded(
                ChunkQueueProcessor &queue_processor,
                Variant p_userdata
            );
    };
}