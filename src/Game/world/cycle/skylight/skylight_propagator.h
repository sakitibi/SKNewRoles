#pragma once

#include "skylight_grid_bounds.h"

#include <cstdint>
#include <functional>
#include <godot_cpp/variant/vector3i.hpp>
#include <vector>

namespace godot {
	class SkylightPropagator {
		public:
			using IsOpaqueFn = std::function<bool(const Vector3i &pos)>;

			struct Config {
				int min_light_level = 0;
				int max_light_level = 15;
				int decay_per_step = 1;
				int horizontal_decay_per_step = 2;
			};

			struct Region {
				int bx0 = 0;
				int bx1 = 0;
				int by0 = 0;
				int by1 = 0;
				int bz0 = 0;
				int bz1 = 0;
			};

		public:
			void propagate(
				const SkylightGridBounds &bounds,
				const Config &config,
				const Region &region,
				const IsOpaqueFn &is_opaque,
				std::vector<unsigned char> &light_levels,
				std::vector<unsigned char> &opaque_state,
				std::vector<int> &queue
			) const;
	};
}