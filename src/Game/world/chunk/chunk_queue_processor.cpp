#include "chunk_queue_processor.h"
#include "chunk_loader.h"
#include <godot_cpp/variant/utility_functions.hpp>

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
    HashMap<Vector2i, int64_t> &pending_tasks
) {
    if (!parent_node) return;

    uint32_t processed_count = 0;

    while (!completed_queue.empty() && processed_count < max_chunks_per_frame) {
        ChunkLoadData *data = completed_queue.front();
        completed_queue.pop();
        processed_count++;

        if (!data) {
            continue;
        }

        Vector2i coord = data->coord;
        Node3D *chunk_node = ChunkLoader::create_chunk_node(coord, chunk_size, data->built_data);
        if (chunk_node) {
            if (loaded_chunks.has(coord) && loaded_chunks[coord]) {
                Node3D *old_node = loaded_chunks[coord];
                if (old_node != chunk_node) {
                    old_node->queue_free();
                }
            }
            parent_node->add_child(chunk_node);
            loaded_chunks[coord] = chunk_node;
            chunk_block_data_map[coord] = data->categorized_positions;
            UtilityFunctions::print(vformat("[ChunkQueueProcessor] Chunk (%d, %d) created and added to scene (queued).", coord.x, coord.y));
        }

        pending_tasks.erase(coord);
        delete data;
    }
}