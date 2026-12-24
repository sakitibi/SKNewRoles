#pragma once

#include <godot_cpp/variant/vector3i.hpp>

namespace godot {
	class SkylightDirtyTracker {
		private:
			bool _has_dirty = false;
			Vector3i _dirty_min = Vector3i(0, 0, 0);
			Vector3i _dirty_max = Vector3i(0, 0, 0);

		public:
			void mark(const Vector3i &pos);
			void mark_range(const Vector3i &min_pos, const Vector3i &max_pos);
			void clear();

			bool has_dirty() const { return _has_dirty; }
			const Vector3i &dirty_min() const { return _dirty_min; }
			const Vector3i &dirty_max() const { return _dirty_max; }
	};
}