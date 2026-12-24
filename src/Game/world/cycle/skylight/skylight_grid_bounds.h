#pragma once

#include <cstddef>
#include <godot_cpp/variant/vector3i.hpp>

namespace godot {
	class SkylightGridBounds {
		public:
			static constexpr std::size_t MAX_GRID_CELLS = 4194304u;

		private:
			int _min_x = -32;
			int _max_x = 32;
			int _min_y = -16;
			int _max_y = 64;
			int _min_z = -32;
			int _max_z = 32;

		public:
			bool set(const Vector3i &min_bound, const Vector3i &max_bound);

			int min_x() const { return _min_x; }
			int max_x() const { return _max_x; }
			int min_y() const { return _min_y; }
			int max_y() const { return _max_y; }
			int min_z() const { return _min_z; }
			int max_z() const { return _max_z; }

			int size_x() const { return _max_x - _min_x + 1; }
			int size_y() const { return _max_y - _min_y + 1; }
			int size_z() const { return _max_z - _min_z + 1; }

			int stride_x() const { return 1; }
			int stride_z() const { return size_x(); }
			int stride_y() const { return size_x() * size_z(); }

			bool in_bounds(const Vector3i &p) const;
			bool in_bounds_xyz(int x, int y, int z) const;
			std::size_t cell_count() const;
			std::size_t to_index(int x, int y, int z) const;
			Vector3i from_index(std::size_t idx) const;
	};
}