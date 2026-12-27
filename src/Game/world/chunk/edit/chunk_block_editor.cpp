#include "chunk_block_editor.h"
#include "chunk_stair_sync.h"
#include <cmath>

using namespace godot;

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
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    int gx = Math::floor(world_pos.x);
    int gy = Math::floor(world_pos.y);
    int gz = Math::floor(world_pos.z);

    int chunk_x = static_cast<int>(std::floor((float)gx / chunk_size));
    int chunk_z = static_cast<int>(std::floor((float)gz / chunk_size));
    Vector2i target_coord(chunk_x, chunk_z);

    Vector3 local_block_pos(
        gx - (chunk_x * chunk_size) + 0.5f,
        gy + 0.5f,
        gz - (chunk_z * chunk_size) + 0.5f
    );

    if (!chunk_block_data_map.has(target_coord)) {
        chunk_block_data_map[target_coord] = HashMap<String, Vector<Vector3>>();
    }

    chunk_block_data_map[target_coord][block_type].push_back(local_block_pos);

    if (ChunkStairSync::is_stair_block_name(block_type)) {
        ChunkStairSync::sync_chunk_stairs_to_world(
            target_coord,
            chunk_size,
            chunk_block_data_map[target_coord],
            world_stair_blocks,
            stair_mutex
        );
    }

    rebuild_chunk_mesh(
        loaded_chunks,
        chunk_block_data_map,
        chunk_size,
        target_coord,
        world_stair_blocks,
        stair_mutex
    );

    int local_x = gx - (chunk_x * static_cast<int>(chunk_size));
    int local_z = gz - (chunk_z * static_cast<int>(chunk_size));
    int chunk_int = static_cast<int>(chunk_size);

    if (local_x == 0) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x - 1, chunk_z), world_stair_blocks, stair_mutex);
    } else if (local_x == chunk_int - 1) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x + 1, chunk_z), world_stair_blocks, stair_mutex);
    }

    if (local_z == 0) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x, chunk_z - 1), world_stair_blocks, stair_mutex);
    } else if (local_z == chunk_int - 1) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x, chunk_z + 1), world_stair_blocks, stair_mutex);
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