#include "indoor_light_world_helper.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

ChunkManager *IndoorLightWorldHelper::resolve_chunk_manager(
	const Node *owner,
	ChunkManager *cached_manager,
	const NodePath &manager_path
) {
	if (cached_manager != nullptr) {
		return cached_manager;
	}
	if (owner != nullptr && !manager_path.is_empty() && owner->is_inside_tree()) {
		Node *node = owner->get_node_or_null(manager_path);
		ChunkManager *cm = Object::cast_to<ChunkManager>(node);
		if (cm != nullptr) {
			return cm;
		}
	}
	return nullptr;
}

bool IndoorLightWorldHelper::is_block_opaque(
	const Node *owner,
	ChunkManager *cached_manager,
	const NodePath &manager_path,
	const Vector3i &block_pos,
	bool &warned_missing_cm
) {
	ChunkManager *cm = resolve_chunk_manager(owner, cached_manager, manager_path);
	if (cm == nullptr) {
		if (!warned_missing_cm) {
			warned_missing_cm = true;
			UtilityFunctions::push_warning("[IndoorLightController] ChunkManager is null; treating blocks as transparent.");
		}
		return false;
	}
	return cm->is_block_solid(block_pos);
}

Vector3i IndoorLightWorldHelper::world_to_block(const Vector3 &world_pos, float voxel_size) {
	const float s = std::max(0.05f, voxel_size);
	return Vector3i(
		static_cast<int>(std::floor(world_pos.x / s)),
		static_cast<int>(std::floor(world_pos.y / s)),
		static_cast<int>(std::floor(world_pos.z / s))
	);
}

std::unordered_set<Vector3i, Vector3iHash> IndoorLightWorldHelper::build_opaque_block_snapshot(
	ChunkManager *chunk_manager
) {
	std::unordered_set<Vector3i, Vector3iHash> opaque_blocks;
	if (chunk_manager == nullptr || chunk_manager->get_chunk_size() <= 0.0f) {
		return opaque_blocks;
	}

	const float chunk_size = chunk_manager->get_chunk_size();
	const int chunk_origin_y = static_cast<int>(std::round(chunk_manager->get_base_y_position()));
	const auto &chunk_data_map = chunk_manager->get_chunk_block_data_map();
	for (const KeyValue<Vector2i, HashMap<String, Vector<Vector3>>> &chunk : chunk_data_map) {
		const int chunk_origin_x = static_cast<int>(std::round(chunk.key.x * chunk_size));
		const int chunk_origin_z = static_cast<int>(std::round(chunk.key.y * chunk_size));
		for (const KeyValue<String, Vector<Vector3>> &block_type : chunk.value) {
			for (const Vector3 &position : block_type.value) {
				opaque_blocks.emplace(
					chunk_origin_x + static_cast<int>(std::round(position.x)),
					chunk_origin_y + static_cast<int>(std::round(position.y)),
					chunk_origin_z + static_cast<int>(std::round(position.z))
				);
			}
		}
	}
	return opaque_blocks;
}