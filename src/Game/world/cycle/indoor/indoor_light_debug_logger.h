#pragma once

#include "../skylight/skylight_grid.h"
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>

namespace godot {
	class IndoorLightDebugLogger {
		public:
			static void log_ceiling_light_at_world_pos(
				const SkylightGrid &grid,
				const Vector3 &world_pos,
				const Vector3i &block_pos,
				int below_level,
				bool below_opaque,
				int ceil_level,
				bool ceil_opaque
			);

			static void debug_log_at_world_pos(
				bool enabled,
				const SkylightGrid &grid,
				const Vector3 &world_pos,
				const Vector3i &block_pos,
				float tod_factor,
				int level,
				float norm_light
			);
	};
}