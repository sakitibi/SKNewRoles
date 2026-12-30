#include "chunk_neighbor_collector.h"
#include "../builders/mesh/chunk_mesh_processor.h"
#include "chunk_mesh_builder.h"
#include "mesh_process_timer.h"

#include <cmath>
#include <cstdlib>
#include <string>

using namespace godot;

std::vector<Vector3i> ChunkNeighborCollector::collect_adjacent_opaque_positions(
	const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
	float chunk_size,
	const Vector2i &chunk_coord,
	uint8_t &loaded_neighbor_mask
) {
    MeshProcessTimer timer("[ChunkNeighborCollector] collect_adjacent_opaque_positions");
	std::vector<Vector3i> positions;
	loaded_neighbor_mask = 0u;
	const int size = static_cast<int>(std::floor(chunk_size));
	if (size <= 0) {
		return positions;
	}

	for (const KeyValue<Vector2i, HashMap<String, Vector<Vector3>>> &chunk : chunk_block_data_map) {
		const Vector2i delta = chunk.key - chunk_coord;
		if (delta.x == 0 && delta.y == 0) {
			continue;
		}
		if (std::abs(delta.x) > 1 || std::abs(delta.y) > 1) {
			continue;
		}

		if (delta.x < 0) {
			loaded_neighbor_mask |= CHUNK_NEIGHBOR_WEST;
		}
		if (delta.x > 0) {
			loaded_neighbor_mask |= CHUNK_NEIGHBOR_EAST;
		}
		if (delta.y < 0) {
			loaded_neighbor_mask |= CHUNK_NEIGHBOR_NORTH;
		}
		if (delta.y > 0) {
			loaded_neighbor_mask |= CHUNK_NEIGHBOR_SOUTH;
		}

		const int origin_x = static_cast<int>(std::floor(chunk.key.x * chunk_size));
		const int origin_z = static_cast<int>(std::floor(chunk.key.y * chunk_size));
		for (const KeyValue<String, Vector<Vector3>> &type : chunk.value) {
			const CharString utf8 = type.key.utf8();
			const char *raw_id = utf8.get_data();
			std::string block_id(raw_id != nullptr ? raw_id : "");
			if (ChunkMeshProcessor::is_stair_id(block_id) ||
				ChunkMeshProcessor::is_dirt_path_id(block_id)) {
				continue;
			}
			for (const Vector3 &pos : type.value) {
				const int local_x = static_cast<int>(std::round(pos.x));
				const int local_z = static_cast<int>(std::round(pos.z));
				positions.emplace_back(
					origin_x + local_x,
					static_cast<int>(std::round(pos.y)),
					origin_z + local_z
				);
			}
		}
	}
	return positions;
}