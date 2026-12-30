#include "chunk_mesh_rebuilder.h"
#include "chunk_neighbor_collector.h"
#include "../builders/chunk_node_applier.h"
#include "mesh_process_timer.h"
#include <cmath>

using namespace godot;

void ChunkMeshRebuilder::rebuild_chunk_mesh(
	HashMap<Vector2i, Node3D *> &loaded_chunks,
	HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
	float chunk_size,
	const Vector2i &chunk_coord,
	const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
	const std::shared_ptr<std::mutex> &stair_mutex
) {
    MeshProcessTimer timer("[ChunkMeshRebuilder] rebuild_chunk_mesh");
	if (!loaded_chunks.has(chunk_coord) || !chunk_block_data_map.has(chunk_coord)) {
		return;
	}

	Node3D *old_chunk_node = loaded_chunks[chunk_coord];
	HashMap<String, Vector<Vector3>> &positions = chunk_block_data_map[chunk_coord];

	const int chunk_origin_y = old_chunk_node != nullptr
		? static_cast<int>(std::floor(old_chunk_node->get_position().y))
		: 0;
	const Vector3i chunk_origin(
		static_cast<int>(std::floor(chunk_coord.x * chunk_size)),
		chunk_origin_y,
		static_cast<int>(std::floor(chunk_coord.y * chunk_size))
	);

	uint8_t loaded_neighbor_mask = 0u;
	std::vector<Vector3i> neighbor_opaque_positions =
		ChunkNeighborCollector::collect_adjacent_opaque_positions(
			chunk_block_data_map,
			chunk_size,
			chunk_coord,
			loaded_neighbor_mask
		);

	PureChunkData new_built_data = ChunkMeshBuilder::build_chunk_data_async(
		positions,
		chunk_origin,
		static_cast<int>(std::floor(chunk_size)),
		world_stair_blocks,
		stair_mutex,
		neighbor_opaque_positions,
		loaded_neighbor_mask
	);

	Node3D *new_chunk_node = memnew(Node3D);
	new_chunk_node->set_name(vformat("Chunk_%d_%d", chunk_coord.x, chunk_coord.y));
	new_chunk_node->set_position(Vector3(
		chunk_coord.x * chunk_size,
		static_cast<float>(chunk_origin_y),
		chunk_coord.y * chunk_size
	));

	ChunkNodeApplier::apply_chunk_data_to_node(new_chunk_node, new_built_data);

	if (old_chunk_node && old_chunk_node->get_parent()) {
		old_chunk_node->get_parent()->add_child(new_chunk_node);
		old_chunk_node->queue_free();
	} else if (old_chunk_node) {
		old_chunk_node->queue_free();
		memdelete(new_chunk_node);
		return;
	}

	loaded_chunks[chunk_coord] = new_chunk_node;
}

ChunkMeshRebuildTaskData *ChunkMeshRebuilder::create_task_data(
	const HashMap<Vector2i, Node3D *> &loaded_chunks,
	const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
	float chunk_size,
	const Vector2i &chunk_coord,
	const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
	const std::shared_ptr<std::mutex> &stair_mutex
) {
	MeshProcessTimer timer("[ChunkMeshRebuilder] create_task_data");
	if (!loaded_chunks.has(chunk_coord) || !chunk_block_data_map.has(chunk_coord)) {
		return nullptr;
	}

	Node3D *existing_node = loaded_chunks[chunk_coord];
	const int chunk_origin_y = existing_node != nullptr
		? static_cast<int>(std::floor(existing_node->get_position().y))
		: 0;

	ChunkMeshRebuildTaskData *task_data = new ChunkMeshRebuildTaskData();
	task_data->chunk_coord = chunk_coord;
	task_data->chunk_size = chunk_size;
	task_data->chunk_origin = Vector3i(
		static_cast<int>(std::floor(chunk_coord.x * chunk_size)),
		chunk_origin_y,
		static_cast<int>(std::floor(chunk_coord.y * chunk_size))
	);
	task_data->positions_snapshot = chunk_block_data_map[chunk_coord];
	task_data->neighbor_opaque_positions =
		ChunkNeighborCollector::collect_adjacent_opaque_positions(
			chunk_block_data_map,
			chunk_size,
			chunk_coord,
			task_data->loaded_neighbor_mask
		);
	task_data->world_stair_blocks = world_stair_blocks;
	task_data->stair_mutex = stair_mutex;
	return task_data;
}

void ChunkMeshRebuilder::build_mesh_data_background(ChunkMeshRebuildTaskData *task_data) {
    MeshProcessTimer timer("[ChunkMeshRebuilder] build_mesh_data_background");
	if (!task_data) {
		return;
	}

	task_data->built_data = ChunkMeshBuilder::build_chunk_data_async(
		task_data->positions_snapshot,
		task_data->chunk_origin,
		static_cast<int>(std::floor(task_data->chunk_size)),
		task_data->world_stair_blocks,
		task_data->stair_mutex,
		task_data->neighbor_opaque_positions,
		task_data->loaded_neighbor_mask
	);
	task_data->has_built_data = true;
}

void ChunkMeshRebuilder::apply_rebuilt_mesh_to_scene(
	HashMap<Vector2i, Node3D *> &loaded_chunks,
	ChunkMeshRebuildTaskData *task_data
) {
	MeshProcessTimer timer("[ChunkMeshRebuilder] apply_rebuilt_mesh_to_scene");
	if (!task_data) {
		return;
	}

	if (!task_data->has_built_data || !loaded_chunks.has(task_data->chunk_coord)) {
		return;
	}

	const Vector2i chunk_coord = task_data->chunk_coord;
	Node3D *old_chunk_node = loaded_chunks[chunk_coord];

	Node3D *new_chunk_node = memnew(Node3D);
	new_chunk_node->set_name(vformat("Chunk_%d_%d", chunk_coord.x, chunk_coord.y));
	new_chunk_node->set_position(Vector3(
		chunk_coord.x * task_data->chunk_size,
		static_cast<float>(task_data->chunk_origin.y),
		chunk_coord.y * task_data->chunk_size
	));

	ChunkNodeApplier::apply_chunk_data_to_node(new_chunk_node, task_data->built_data);

	if (old_chunk_node && old_chunk_node->get_parent()) {
		old_chunk_node->get_parent()->add_child(new_chunk_node);
		old_chunk_node->queue_free();
	} else if (old_chunk_node) {
		old_chunk_node->queue_free();
		memdelete(new_chunk_node);
		return;
	}

	loaded_chunks[chunk_coord] = new_chunk_node;
}