#include "skylight_grid.h"

#include <algorithm>
#include <cstdint>
#include <queue>
#include <unordered_set>

using namespace godot;

namespace {
	constexpr std::size_t MAX_RECOMPUTE_CELLS = 262144u;
}

bool SkylightGrid::_in_bounds(const Vector3i &p) const {
	return p.x >= _min_x && p.x <= _max_x &&
	       p.y >= _min_y && p.y <= _max_y &&
	       p.z >= _min_z && p.z <= _max_z;
}

void SkylightGrid::set_bounds(const Vector3i &min_bound, const Vector3i &max_bound) {
	_min_x = std::min(min_bound.x, max_bound.x);
	_max_x = std::max(min_bound.x, max_bound.x);
	_min_y = std::min(min_bound.y, max_bound.y);
	_max_y = std::max(min_bound.y, max_bound.y);
	_min_z = std::min(min_bound.z, max_bound.z);
	_max_z = std::max(min_bound.z, max_bound.z);
}

void SkylightGrid::set_decay_per_step(int decay) {
	_decay_per_step = std::clamp(decay, 1, MAX_LIGHT_LEVEL);
}

int SkylightGrid::get_decay_per_step() const {
	return _decay_per_step;
}

void SkylightGrid::recompute(const IsOpaqueFn &is_opaque) {
	_light_levels.clear();
	if (!is_opaque) {
		return;
	}

	const uint64_t sx = static_cast<uint64_t>(static_cast<int64_t>(_max_x) - static_cast<int64_t>(_min_x) + 1);
	const uint64_t sy = static_cast<uint64_t>(static_cast<int64_t>(_max_y) - static_cast<int64_t>(_min_y) + 1);
	const uint64_t sz = static_cast<uint64_t>(static_cast<int64_t>(_max_z) - static_cast<int64_t>(_min_z) + 1);
	if (sx == 0 || sy == 0 || sz == 0 || sx * sy * sz > MAX_RECOMPUTE_CELLS) {
		return;
	}

	std::unordered_set<Vector3i, Vec3iHash> opaque_cache;
	auto check_opaque = [&is_opaque, &opaque_cache](const Vector3i &p) -> bool {
		if (opaque_cache.find(p) != opaque_cache.end()) {
			return true;
		}
		if (is_opaque(p)) {
			opaque_cache.insert(p);
			return true;
		}
		return false;
	};

	std::queue<Vector3i> queue;

	for (int x = _min_x; x <= _max_x; ++x) {
		for (int z = _min_z; z <= _max_z; ++z) {
			bool open_to_sky = true;
			for (int y = _max_y; y >= _min_y; --y) {
				Vector3i pos(x, y, z);
				if (check_opaque(pos)) {
					open_to_sky = false;
					_light_levels[pos] = MIN_LIGHT_LEVEL;
				} else if (open_to_sky) {
					_light_levels[pos] = MAX_LIGHT_LEVEL;
					queue.push(pos);
				} else {
					_light_levels[pos] = MIN_LIGHT_LEVEL;
				}
			}
		}
	}

	static const Vector3i dirs[6] = {
		Vector3i(1, 0, 0), Vector3i(-1, 0, 0),
		Vector3i(0, 1, 0), Vector3i(0, -1, 0),
		Vector3i(0, 0, 1), Vector3i(0, 0, -1)
	};

	std::size_t steps = 0;
	const std::size_t max_steps = MAX_RECOMPUTE_CELLS * 6u;
	while (!queue.empty() && steps < max_steps) {
		++steps;
		Vector3i current = queue.front();
		queue.pop();

		int current_level = _light_levels[current];
		int next_level = std::max(MIN_LIGHT_LEVEL, current_level - _decay_per_step);
		if (next_level <= MIN_LIGHT_LEVEL) {
			continue;
		}

		for (const Vector3i &d : dirs) {
			Vector3i next = current + d;
			if (!_in_bounds(next) || check_opaque(next)) {
				continue;
			}

			int &existing = _light_levels[next];
			if (next_level > existing) {
				existing = next_level;
				queue.push(next);
			}
		}
	}
}

int SkylightGrid::get_skylight_level(const Vector3i &pos) const {
	auto it = _light_levels.find(pos);
	if (it == _light_levels.end()) {
		const bool within_height = pos.y >= _min_y && pos.y <= _max_y;
		const bool on_x_boundary =
			(pos.x == _min_x - 1 || pos.x == _max_x + 1) &&
			pos.z >= _min_z && pos.z <= _max_z;
		const bool on_z_boundary =
			(pos.z == _min_z - 1 || pos.z == _max_z + 1) &&
			pos.x >= _min_x && pos.x <= _max_x;
		if (within_height && (on_x_boundary || on_z_boundary)) {
			return MAX_LIGHT_LEVEL;
		}
		return MIN_LIGHT_LEVEL;
	}
	return std::clamp(it->second, MIN_LIGHT_LEVEL, MAX_LIGHT_LEVEL);
}

float SkylightGrid::get_skylight_normalized(const Vector3i &pos) const {
	return static_cast<float>(get_skylight_level(pos)) / static_cast<float>(MAX_LIGHT_LEVEL);
}