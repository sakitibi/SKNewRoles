#pragma once

#include "skylight_dirty_tracker.h"
#include "skylight_grid_bounds.h"
#include "skylight_propagator.h"

#include <cstdint>
#include <functional>
#include <godot_cpp/variant/vector3i.hpp>
#include <vector>

namespace godot {
	class SkylightGrid {
		public:
			static constexpr int MIN_LIGHT_LEVEL = 0;
			static constexpr int MAX_LIGHT_LEVEL = 15;

			using IsOpaqueFn = std::function<bool(const Vector3i &pos)>;

		private:
			SkylightGridBounds _bounds;
			SkylightDirtyTracker _dirty;
			SkylightPropagator _propagator;

			int _decay_per_step = 1;
			bool _has_grid = false;
			std::vector<uint8_t> _light_levels;

			int _propagation_radius() const;
			SkylightPropagator::Config _propagator_config() const;

		public:
			void set_bounds(const Vector3i &min_bound, const Vector3i &max_bound);
			void set_decay_per_step(int decay);
			int get_decay_per_step() const;

			void mark_dirty(const Vector3i &pos);
			void mark_dirty(const Vector3i &min_pos, const Vector3i &max_pos);
			void clear_dirty();
			bool has_dirty() const { return _dirty.has_dirty(); }

			void recompute(const IsOpaqueFn &is_opaque);
			void recompute_dirty(const IsOpaqueFn &is_opaque);

			int get_skylight_level(const Vector3i &pos) const;
			float get_skylight_normalized(const Vector3i &pos) const;
			bool contains(const Vector3i &pos) const { return _has_grid && _bounds.in_bounds(pos); }
	};
}