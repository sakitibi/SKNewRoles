#include "skylight_grid.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

using namespace godot;

int SkylightGrid::_propagation_radius() const {
	const int step = std::max(1, _decay_per_step);
	return (MAX_LIGHT_LEVEL + step - 1) / step + 1;
}

SkylightPropagator::Config SkylightGrid::_propagator_config() const {
	return SkylightPropagator::Config{
		MIN_LIGHT_LEVEL,
		MAX_LIGHT_LEVEL,
		_decay_per_step
	};
}

void SkylightGrid::set_bounds(const Vector3i &min_bound, const Vector3i &max_bound) {
	if (_bounds.set(min_bound, max_bound)) {
		_has_grid = false;
		_light_levels.clear();
		_dirty.clear();
	}
}

void SkylightGrid::set_decay_per_step(int decay) {
	_decay_per_step = std::clamp(decay, 1, MAX_LIGHT_LEVEL);
}

int SkylightGrid::get_decay_per_step() const {
	return _decay_per_step;
}

void SkylightGrid::mark_dirty(const Vector3i &pos) {
	_dirty.mark(pos);
}

void SkylightGrid::mark_dirty(const Vector3i &min_pos, const Vector3i &max_pos) {
	_dirty.mark_range(min_pos, max_pos);
}

void SkylightGrid::clear_dirty() {
	_dirty.clear();
}

void SkylightGrid::recompute(const IsOpaqueFn &is_opaque) {
	if (!is_opaque) {
		_light_levels.clear();
		_has_grid = false;
		_dirty.clear();
		return;
	}

	const std::size_t count = _bounds.cell_count();
	if (count == 0u) {
		_light_levels.clear();
		_has_grid = false;
		_dirty.clear();
		return;
	}

	_light_levels.assign(count, static_cast<uint8_t>(MIN_LIGHT_LEVEL));
	std::vector<uint8_t> opaque_state(count, 0u);
	std::vector<int32_t> queue;
	queue.reserve(count / 4u + 64u);

	const SkylightPropagator::Region full_region{
		_bounds.min_x(), _bounds.max_x(),
		_bounds.min_y(), _bounds.max_y(),
		_bounds.min_z(), _bounds.max_z()
	};

	_propagator.propagate(
		_bounds,
		_propagator_config(),
		full_region,
		is_opaque,
		_light_levels,
		opaque_state,
		queue
	);

	_has_grid = true;
	_dirty.clear();
}

void SkylightGrid::recompute_dirty(const IsOpaqueFn &is_opaque) {
	if (!is_opaque) {
		return;
	}

	const std::size_t count = _bounds.cell_count();
	if (count == 0u) {
		return;
	}

	if (!_has_grid || _light_levels.size() != count) {
		recompute(is_opaque);
		return;
	}

	if (!_dirty.has_dirty()) {
		return;
	}

	const int pad = _propagation_radius();
	const Vector3i &dmin = _dirty.dirty_min();
	const Vector3i &dmax = _dirty.dirty_max();

	const SkylightPropagator::Region dirty_region{
		std::clamp(dmin.x - pad, _bounds.min_x(), _bounds.max_x()),
		std::clamp(dmax.x + pad, _bounds.min_x(), _bounds.max_x()),
		std::clamp(dmin.y - pad, _bounds.min_y(), _bounds.max_y()),
		std::clamp(dmax.y + pad, _bounds.min_y(), _bounds.max_y()),
		std::clamp(dmin.z - pad, _bounds.min_z(), _bounds.max_z()),
		std::clamp(dmax.z + pad, _bounds.min_z(), _bounds.max_z())
	};

	std::vector<uint8_t> opaque_state(count, 0u);
	std::vector<int32_t> queue;
	queue.reserve(1024u);

	_propagator.propagate(
		_bounds,
		_propagator_config(),
		dirty_region,
		is_opaque,
		_light_levels,
		opaque_state,
		queue
	);

	_dirty.clear();
}

int SkylightGrid::get_skylight_level(const Vector3i &pos) const {
	if (!_has_grid || !_bounds.in_bounds(pos)) {
		return MIN_LIGHT_LEVEL;
	}
	const std::size_t idx = _bounds.to_index(pos.x, pos.y, pos.z);
	if (idx >= _light_levels.size()) {
		return MIN_LIGHT_LEVEL;
	}
	return std::clamp(static_cast<int>(_light_levels[idx]), MIN_LIGHT_LEVEL, MAX_LIGHT_LEVEL);
}

float SkylightGrid::get_skylight_normalized(const Vector3i &pos) const {
	return static_cast<float>(get_skylight_level(pos)) / static_cast<float>(MAX_LIGHT_LEVEL);
}