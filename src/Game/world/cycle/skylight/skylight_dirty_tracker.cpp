#include "skylight_dirty_tracker.h"

#include <algorithm>

using namespace godot;

void SkylightDirtyTracker::mark(const Vector3i &pos) {
	mark_range(pos, pos);
}

void SkylightDirtyTracker::mark_range(const Vector3i &min_pos, const Vector3i &max_pos) {
	const Vector3i lo(
		std::min(min_pos.x, max_pos.x),
		std::min(min_pos.y, max_pos.y),
		std::min(min_pos.z, max_pos.z)
	);
	const Vector3i hi(
		std::max(min_pos.x, max_pos.x),
		std::max(min_pos.y, max_pos.y),
		std::max(min_pos.z, max_pos.z)
	);

	if (!_has_dirty) {
		_dirty_min = lo;
		_dirty_max = hi;
		_has_dirty = true;
	} else {
		_dirty_min.x = std::min(_dirty_min.x, lo.x);
		_dirty_min.y = std::min(_dirty_min.y, lo.y);
		_dirty_min.z = std::min(_dirty_min.z, lo.z);
		_dirty_max.x = std::max(_dirty_max.x, hi.x);
		_dirty_max.y = std::max(_dirty_max.y, hi.y);
		_dirty_max.z = std::max(_dirty_max.z, hi.z);
	}
}

void SkylightDirtyTracker::clear() {
	_has_dirty = false;
}