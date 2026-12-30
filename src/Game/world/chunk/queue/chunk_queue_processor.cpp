#include "chunk_queue_processor.h"
#include "../loader/chunk_loader.h"
#include "../mesh/mesh_process_timer.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <utility>
#include <vector>

using namespace godot;

ChunkQueueProcessor::ChunkQueueProcessor() {}

ChunkQueueProcessor::~ChunkQueueProcessor() {
    while (!completed_queue.empty()) {
        ChunkLoadData *data = completed_queue.front();
        completed_queue.pop();
        delete data;
    }
}

void ChunkQueueProcessor::push_completed_data(ChunkLoadData *data) {
    if (data) {
        completed_queue.push(data);
    }
}

bool ChunkQueueProcessor::is_queue_empty() const {
    return completed_queue.empty();
}

size_t ChunkQueueProcessor::get_queue_size() const {
    return completed_queue.size();
}

void ChunkQueueProcessor::process_queue(
	Node3D *parent_node,
	float chunk_size,
	HashMap<Vector2i, Node3D *> &loaded_chunks,
	HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
	HashMap<Vector2i, int64_t> &pending_tasks,
	std::vector<Vector2i> *out_processed_coords
) {
    MeshProcessTimer timer("[ChunkQueueProcessor] process_queue");
	if (!parent_node) return;
	(void)chunk_size;

	uint32_t processed_count = 0;

	while (!completed_queue.empty() && processed_count < max_chunks_per_frame) {
		ChunkLoadData *data = completed_queue.front();
		completed_queue.pop();
		processed_count++;

		if (!data) {
			continue;
		}

		const Vector2i coord = data->coord;
		if (loaded_chunks.has(coord) && loaded_chunks[coord]) {
			ChunkLoader::apply_chunk_mesh_to_node(loaded_chunks[coord], data->built_data);
			chunk_block_data_map[coord] = std::move(data->categorized_positions);
			if (out_processed_coords != nullptr) {
				out_processed_coords->push_back(coord);
			}
		}

		pending_tasks.erase(coord);
		delete data;
	}
}