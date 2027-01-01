#pragma once

#include "../skylight/skylight_grid.h"
#include "../../chunk/core/chunk_manager.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
	class IndoorLightController : public Node {
		GDCLASS(IndoorLightController, Node);

		private:
			SkylightGrid _grid;
			ChunkManager *_chunk_manager = nullptr;
			NodePath _chunk_manager_path;
			NodePath _day_night_manager_path;
			float _voxel_size = 1.0f;
			float _night_ambient_factor = 0.15f;
			bool _enable_debug_logs = true;
			mutable bool _warned_missing_cm = false;

			ChunkManager *_resolve_chunk_manager() const;
			bool _is_block_opaque(const Vector3i &block_pos) const;
			float _get_time_of_day_factor() const;
			Vector3i _world_to_block(const Vector3 &world_pos) const;
			void debug_log_at_world_pos(const Vector3 &world_pos) const;

			void mark_dirty_range(const Vector3i &min_pos, const Vector3i &max_pos);
			void rebuild_skylight_dirty();

		protected:
			static void _bind_methods();

		public:
			void set_chunk_manager(ChunkManager *p_chunk_manager);
			ChunkManager *get_chunk_manager() const;

			void set_chunk_manager_path(const NodePath &path);
			NodePath get_chunk_manager_path() const;

			void set_day_night_manager_path(const NodePath &path);
			NodePath get_day_night_manager_path() const;

			void set_voxel_size(float size);
			float get_voxel_size() const;

			void set_debug_logs_enabled(bool enabled);
			bool is_debug_logs_enabled() const;
			void log_ceiling_light_at_world_pos(const Vector3 &world_pos) const;

			void set_decay_per_step(int decay);
			int get_decay_per_step() const;

			void set_night_ambient_factor(float factor);
			float get_night_ambient_factor() const;

			void set_bounds(const Vector3i &min_bound, const Vector3i &max_bound);
			void rebuild_skylight();

			int get_light_level_at_block_pos(const Vector3i &block_pos) const;
			int get_light_level_at_world_pos(const Vector3 &world_pos) const;

			float get_light_at_block_pos(const Vector3i &block_pos) const;
			float get_light_at_world_pos(const Vector3 &world_pos) const;

			void apply_tint_to_node(Node *target, const Vector3 &world_pos, const Color &base_color = Color(1, 1, 1, 1)) const;
	};
}