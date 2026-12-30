#include "chunk_async_mesh_coordinator.h"
#include "mesh_process_timer.h"
#include <cstdint>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void ChunkAsyncMeshCoordinator::request_rebuild(
    Node *owner_node,
    const char *worker_method_name,
    HashMap<Vector2i, Node3D *> &loaded_chunks,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    float chunk_size,
    const Vector2i &coord,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    MeshProcessTimer timer("[ChunkAsyncMeshCoordinator] request_rebuild");
    if (owner_node == nullptr || !owner_node->is_inside_tree() || worker_method_name == nullptr) {
        return;
    }

    WorkerThreadPool *wtp = WorkerThreadPool::get_singleton();
    if (wtp == nullptr) {
        return;
    }

    ChunkMeshRebuildTaskData *task_data = ChunkBlockEditor::create_mesh_rebuild_task_data(
        loaded_chunks,
        chunk_block_data_map,
        chunk_size,
        coord,
        world_stair_blocks,
        stair_mutex
    );
    if (task_data == nullptr) {
        return;
    }

    const uint64_t ptr_val = reinterpret_cast<uint64_t>(task_data);
    const int64_t task_id = wtp->add_task(
        Callable(owner_node, worker_method_name).bind(ptr_val),
        false
    );
    if (task_id < 0) {
        delete task_data;
        UtilityFunctions::printerr(vformat(
            "[ChunkAsyncMeshCoordinator] Failed to queue mesh rebuild for chunk (%d, %d)",
            coord.x,
            coord.y
        ));
    }
}

void ChunkAsyncMeshCoordinator::run_background_build(
    Node *owner_node,
    const char *done_method_name,
    Variant p_userdata
) {
    MeshProcessTimer timer("[ChunkAsyncMeshCoordinator] run_background_build");
    const uint64_t ptr_val = p_userdata;
    ChunkMeshRebuildTaskData *task_data = reinterpret_cast<ChunkMeshRebuildTaskData *>(ptr_val);
    if (task_data == nullptr) {
        return;
    }

    ChunkBlockEditor::build_mesh_data_background(task_data);
    if (owner_node != nullptr && owner_node->is_inside_tree() && done_method_name != nullptr) {
        owner_node->call_deferred(done_method_name, ptr_val);
    } else {
        delete task_data;
    }
}

void ChunkAsyncMeshCoordinator::apply_completed_build(
    Node *owner_node,
    HashMap<Vector2i, Node3D *> &loaded_chunks,
    Variant p_userdata
) {
    MeshProcessTimer timer("[ChunkAsyncMeshCoordinator] apply_completed_build");
    const uint64_t ptr_val = p_userdata;
    ChunkMeshRebuildTaskData *task_data = reinterpret_cast<ChunkMeshRebuildTaskData *>(ptr_val);
    if (task_data == nullptr) {
        return;
    }

    if (owner_node != nullptr && owner_node->is_inside_tree()) {
        ChunkBlockEditor::apply_rebuilt_mesh_to_scene(loaded_chunks, task_data);
    }
    delete task_data;
}