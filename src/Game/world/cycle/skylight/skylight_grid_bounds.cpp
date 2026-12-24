#include "skylight_grid_bounds.h"

#include <algorithm>
#include <cstdint>

using namespace godot;

bool SkylightGridBounds::set(const Vector3i &min_bound, const Vector3i &max_bound) {
	const int nx0 = std::min(min_bound.x, max_bound.x);
	const int nx1 = std::max(min_bound.x, max_bound.x);
	const int ny0 = std::min(min_bound.y, max_bound.y);
	const int ny1 = std::max(min_bound.y, max_bound.y);
	const int nz0 = std::min(min_bound.z, max_bound.z);
	const int nz1 = std::max(min_bound.z, max_bound.z);

	const bool changed =
		(nx0 != _min_x || nx1 != _max_x ||
		 ny0 != _min_y || ny1 != _max_y ||
		 nz0 != _min_z || nz1 != _max_z);

	_min_x = nx0;
	_max_x = nx1;
	_min_y = ny0;
	_max_y = ny1;
	_min_z = nz0;
	_max_z = nz1;

	return changed;
}

bool SkylightGridBounds::in_bounds(const Vector3i &p) const {
	return in_bounds_xyz(p.x, p.y, p.z);
}

bool SkylightGridBounds::in_bounds_xyz(int x, int y, int z) const {
	return x >= _min_x && x <= _max_x &&
	       y >= _min_y && y <= _max_y &&
	       z >= _min_z && z <= _max_z;
}

std::size_t SkylightGridBounds::cell_count() const {
	if (_max_x < _min_x || _max_y < _min_y || _max_z < _min_z) {
		return 0u;
	}
	const uint64_t sx = static_cast<uint64_t>(static_cast<int64_t>(_max_x) - static_cast<int64_t>(_min_x) + 1);
	const uint64_t sy = static_cast<uint64_t>(static_cast<int64_t>(_max_y) - static_cast<int64_t>(_min_y) + 1);
	const uint64_t sz = static_cast<uint64_t>(static_cast<int64_t>(_max_z) - static_cast<int64_t>(_min_z) + 1);
	const uint64_t total = sx * sy * sz;
	if (total == 0u || total > MAX_GRID_CELLS) {
		return 0u;
	}
	return static_cast<std::size_t>(total);
}

std::size_t SkylightGridBounds::to_index(int x, int y, int z) const {
	const std::size_t sx = static_cast<std::size_t>(size_x());
	const std::size_t sz = static_cast<std::size_t>(size_z());
	const std::size_t lx = static_cast<std::size_t>(x - _min_x);
	const std::size_t ly = static_cast<std::size_t>(y - _min_y);
	const std::size_t lz = static_cast<std::size_t>(z - _min_z);
	return lx + sx * (lz + sz * ly);
}

Vector3i SkylightGridBounds::from_index(std::size_t idx) const {
	const std::size_t sx = static_cast<std::size_t>(size_x());
	const std::size_t sz = static_cast<std::size_t>(size_z());
	const std::size_t lx = idx % sx;
	const std::size_t rem = idx / sx;
	const std::size_t lz = rem % sz;
	const std::size_t ly = rem / sz;
	return Vector3i(
		_min_x + static_cast<int>(lx),
		_min_y + static_cast<int>(ly),
		_min_z + static_cast<int>(lz)
	);
}