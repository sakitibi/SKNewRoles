#include "skylight_grid.h"

#include <algorithm>
#include <queue>

using namespace godot;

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

	std::queue<Vector3i> queue;

	for (int x = _min_x; x <= _max_x; ++x) {
		for (int z = _min_z; z <= _max_z; ++z) {
			bool open_to_sky = true;
			for (int y = _max_y; y >= _min_y; --y) {
				Vector3i pos(x, y, z);
				if (is_opaque(pos)) {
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

	while (!queue.empty()) {
		Vector3i current = queue.front();
		queue.pop();

		int current_level = _light_levels[current];
		int next_level = std::max(MIN_LIGHT_LEVEL, current_level - _decay_per_step);
		if (next_level <= MIN_LIGHT_LEVEL) {
			continue;
		}

		for (const Vector3i &d : dirs) {
			Vector3i next = current + d;
			if (!_in_bounds(next) || is_opaque(next)) {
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
		return _in_bounds(pos) ? MIN_LIGHT_LEVEL : MAX_LIGHT_LEVEL;
	}
	return std::clamp(it->second, MIN_LIGHT_LEVEL, MAX_LIGHT_LEVEL);
}

float SkylightGrid::get_skylight_normalized(const Vector3i &pos) const {
	return static_cast<float>(get_skylight_level(pos)) / static_cast<float>(MAX_LIGHT_LEVEL);
}