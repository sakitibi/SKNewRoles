#include "chunk_async_load_pipeline.h"
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void ChunkAsyncLoadPipeline::run_load_task(
    Node *owner_node,
    const char *on_collision_loaded_method,
    Variant p_userdata
) {
    const uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (data == nullptr) {
        return;
    }

    ChunkLoader::async_load_collision_worker(data);
    if (owner_node != nullptr) {
        owner_node->call_deferred(on_collision_loaded_method, ptr_val);
    }
}

void ChunkAsyncLoadPipeline::handle_collision_loaded(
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
) {
    const uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (data == nullptr) {
        return;
    }

    const Vector2i coord = data->coord;

    if (data->has_data) {
        chunk_biome_data_map[coord] = data->block_biomes;
        chunk_block_data_map[coord] = data->categorized_positions;
        Node3D *chunk_node = ChunkLoader::create_collision_chunk_node(
            coord,
            chunk_size,
            data->collision_faces
        );
        if (owner_node != nullptr) {
            owner_node->add_child(chunk_node);
        }
        loaded_chunks[coord] = chunk_node;
        if (mark_dirty_chunk) {
            mark_dirty_chunk(coord);
        }
        initial_load_started = true;

        const int64_t task_id = WorkerThreadPool::get_singleton()->add_task(
            Callable(owner_node, build_mesh_method).bind(ptr_val),
            false
        );
        if (task_id < 0) {
            pending_tasks.erase(coord);
            delete data;
            UtilityFunctions::printerr(vformat(
                "[ChunkAsyncLoadPipeline] Failed to queue mesh task for chunk (%d, %d)",
                coord.x,
                coord.y
            ));
            return;
        }
        pending_tasks[coord] = task_id;
    } else {
        pending_tasks.erase(coord);
        delete data;
    }
}

void ChunkAsyncLoadPipeline::run_build_mesh_task(
    Node *owner_node,
    const char *on_mesh_loaded_method,
    Variant p_userdata
) {
    const uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (data == nullptr) {
        return;
    }

    ChunkLoader::async_build_mesh_worker(data);
    if (owner_node != nullptr) {
        owner_node->call_deferred(on_mesh_loaded_method, ptr_val);
    }
}

void ChunkAsyncLoadPipeline::handle_mesh_loaded(
    ChunkQueueProcessor &queue_processor,
    Variant p_userdata
) {
    const uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (data == nullptr) {
        return;
    }

    queue_processor.push_completed_data(data);
}