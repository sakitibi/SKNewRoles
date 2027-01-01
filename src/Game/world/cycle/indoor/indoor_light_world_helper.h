#pragma once

#include "../../chunk/core/chunk_manager.h"
#include "../../chunk/mesh/chunk_mesh_types.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <unordered_set>

namespace godot {
	class IndoorLightWorldHelper {
		public:
			static ChunkManager *resolve_chunk_manager(
				const Node *owner,
				ChunkManager *cached_manager,
				const NodePath &manager_path
			);

			static bool is_block_opaque(
				const Node *owner,
				ChunkManager *cached_manager,
				const NodePath &manager_path,
				const Vector3i &block_pos,
				bool &warned_missing_cm
			);

			static Vector3i world_to_block(const Vector3 &world_pos, float voxel_size);

			static std::unordered_set<Vector3i, Vector3iHash> build_opaque_block_snapshot(
				ChunkManager *chunk_manager
			);
	};
}