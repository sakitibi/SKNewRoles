#include "chunk_block_editor.h"
#include "chunk_stair_sync.h"
#include <algorithm>
#include <cmath>
#include <vector>

using namespace godot;

namespace {
    bool is_valid_world_pos(const Vector3 &pos) {
        return std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z);
    }

    void schedule_or_rebuild_chunk(
        const Vector2i &coord,
        HashMap<Vector2i, Node3D*> &loaded_chunks,
        HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
        float chunk_size,
        const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
        const std::shared_ptr<std::mutex> &stair_mutex,
        const ChunkBlockEditor::RebuildRequestCallback &on_request_async_rebuild,
        std::vector<Vector2i> &scheduled_coords
    ) {
        if (std::find(scheduled_coords.begin(), scheduled_coords.end(), coord) != scheduled_coords.end()) {
            return;
        }
        scheduled_coords.push_back(coord);

        if (on_request_async_rebuild) {
            on_request_async_rebuild(coord);
        } else {
            ChunkBlockEditor::rebuild_chunk_mesh(
                loaded_chunks,
                chunk_block_data_map,
                chunk_size,
                coord,
                world_stair_blocks,
                stair_mutex
            );
        }
    }
}

ChunkBlockEditor::ChunkBlockEditor() {}
ChunkBlockEditor::~ChunkBlockEditor() {}

void ChunkBlockEditor::_bind_methods() {
}

void ChunkBlockEditor::add_block_at_world_pos(
    HashMap<Vector2i, Node3D*> &loaded_chunks,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    float chunk_size,
    const Vector3 &world_pos,
    const String &block_type,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    const RebuildRequestCallback &on_request_async_rebuild
) {
    if (!is_valid_world_pos(world_pos)) {
        return;
    }

    const float effective_size = (std::isfinite(chunk_size) && chunk_size > 0.0f) ? chunk_size : 16.0f;
    const int chunk_int = static_cast<int>(std::floor(effective_size));
    if (chunk_int <= 0) {
        return;
    }

    const int gx = static_cast<int>(std::floor(world_pos.x));
    const int gy = static_cast<int>(std::floor(world_pos.y));
    const int gz = static_cast<int>(std::floor(world_pos.z));

    const int chunk_x = static_cast<int>(std::floor(static_cast<float>(gx) / effective_size));
    const int chunk_z = static_cast<int>(std::floor(static_cast<float>(gz) / effective_size));
    const Vector2i target_coord(chunk_x, chunk_z);

    const Vector3 local_block_pos(
        static_cast<float>(gx - chunk_x * chunk_int) + 0.5f,
        static_cast<float>(gy) + 0.5f,
        static_cast<float>(gz - chunk_z * chunk_int) + 0.5f
    );

    if (!chunk_block_data_map.has(target_coord)) {
        chunk_block_data_map[target_coord] = HashMap<String, Vector<Vector3>>();
    }

    chunk_block_data_map[target_coord][block_type].push_back(local_block_pos);

    if (ChunkStairSync::is_stair_block_name(block_type)) {
        ChunkStairSync::sync_chunk_stairs_to_world(
            target_coord,
            effective_size,
            chunk_block_data_map[target_coord],
            world_stair_blocks,
            stair_mutex
        );
    }

    std::vector<Vector2i> scheduled_coords;
    scheduled_coords.reserve(3);

    schedule_or_rebuild_chunk(
        target_coord,
        loaded_chunks,
        chunk_block_data_map,
        effective_size,
        world_stair_blocks,
        stair_mutex,
        on_request_async_rebuild,
        scheduled_coords
    );

    const int local_x = gx - (chunk_x * chunk_int);
    const int local_z = gz - (chunk_z * chunk_int);

    if (local_x == 0) {
        schedule_or_rebuild_chunk(
            Vector2i(chunk_x - 1, chunk_z),
            loaded_chunks,
            chunk_block_data_map,
            effective_size,
            world_stair_blocks,
            stair_mutex,
            on_request_async_rebuild,
            scheduled_coords
        );
    } else if (local_x == chunk_int - 1) {
        schedule_or_rebuild_chunk(
            Vector2i(chunk_x + 1, chunk_z),
            loaded_chunks,
            chunk_block_data_map,
            effective_size,
            world_stair_blocks,
            stair_mutex,
            on_request_async_rebuild,
            scheduled_coords
        );
    }

    if (local_z == 0) {
        schedule_or_rebuild_chunk(
            Vector2i(chunk_x, chunk_z - 1),
            loaded_chunks,
            chunk_block_data_map,
            effective_size,
            world_stair_blocks,
            stair_mutex,
            on_request_async_rebuild,
            scheduled_coords
        );
    } else if (local_z == chunk_int - 1) {
        schedule_or_rebuild_chunk(
            Vector2i(chunk_x, chunk_z + 1),
            loaded_chunks,
            chunk_block_data_map,
            effective_size,
            world_stair_blocks,
            stair_mutex,
            on_request_async_rebuild,
            scheduled_coords
        );
    }
}

void ChunkBlockEditor::rebuild_chunk_mesh(
    HashMap<Vector2i, Node3D*> &loaded_chunks,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    float chunk_size,
    const Vector2i &chunk_coord,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    ChunkMeshRebuilder::rebuild_chunk_mesh(
        loaded_chunks,
        chunk_block_data_map,
        chunk_size,
        chunk_coord,
        world_stair_blocks,
        stair_mutex
    );
}

ChunkMeshRebuildTaskData *ChunkBlockEditor::create_mesh_rebuild_task_data(
    const HashMap<Vector2i, Node3D*> &loaded_chunks,
    const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    float chunk_size,
    const Vector2i &chunk_coord,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    return ChunkMeshRebuilder::create_task_data(
        loaded_chunks,
        chunk_block_data_map,
        chunk_size,
        chunk_coord,
        world_stair_blocks,
        stair_mutex
    );
}

void ChunkBlockEditor::build_mesh_data_background(ChunkMeshRebuildTaskData *task_data) {
    ChunkMeshRebuilder::build_mesh_data_background(task_data);
}

void ChunkBlockEditor::apply_rebuilt_mesh_to_scene(
    HashMap<Vector2i, Node3D*> &loaded_chunks,
    ChunkMeshRebuildTaskData *task_data
) {
    ChunkMeshRebuilder::apply_rebuilt_mesh_to_scene(loaded_chunks, task_data);
}