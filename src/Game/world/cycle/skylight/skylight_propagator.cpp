#include "skylight_propagator.h"

#include <algorithm>
#include <cstddef>

using namespace godot;

void SkylightPropagator::propagate(
	const SkylightGridBounds &bounds,
	const Config &config,
	const Region &region,
	const IsOpaqueFn &is_opaque,
	std::vector<unsigned char> &light_levels,
	std::vector<unsigned char> &opaque_state,
	std::vector<int> &queue
) const {
	auto is_cell_opaque = [&](int x, int y, int z, std::size_t idx) -> bool {
		unsigned char &st = opaque_state[idx];
		if (st == 0u) {
			st = is_opaque(Vector3i(x, y, z)) ? 2u : 1u;
		}
		return st == 2u;
	};

	const int max_y = bounds.max_y();
	const unsigned char min_u8 = static_cast<unsigned char>(config.min_light_level);
	const unsigned char max_u8 = static_cast<unsigned char>(config.max_light_level);

	for (int x = region.bx0; x <= region.bx1; ++x) {
		for (int z = region.bz0; z <= region.bz1; ++z) {
			bool open_to_sky = true;

			for (int y = max_y; y > region.by1; --y) {
				const std::size_t idx = bounds.to_index(x, y, z);
				if (is_cell_opaque(x, y, z, idx)) {
					open_to_sky = false;
				}
			}

			for (int y = region.by1; y >= region.by0; --y) {
				const std::size_t idx = bounds.to_index(x, y, z);
				if (is_cell_opaque(x, y, z, idx)) {
					open_to_sky = false;
					light_levels[idx] = min_u8;
				} else if (open_to_sky) {
					light_levels[idx] = max_u8;
					queue.push_back(static_cast<int>(idx));
				} else {
					light_levels[idx] = min_u8;
				}
			}
		}
	}

	const bool is_subregion =
		(region.bx0 > bounds.min_x() || region.bx1 < bounds.max_x() ||
		 region.by0 > bounds.min_y() || region.by1 < bounds.max_y() ||
		 region.bz0 > bounds.min_z() || region.bz1 < bounds.max_z());

	if (is_subregion) {
		auto seed_if_lit = [&](int x, int y, int z) {
			if (!bounds.in_bounds_xyz(x, y, z)) {
				return;
			}
			const std::size_t idx = bounds.to_index(x, y, z);
			if (light_levels[idx] > min_u8 && !is_cell_opaque(x, y, z, idx)) {
				queue.push_back(static_cast<int>(idx));
			}
		};

		if (region.bx0 > bounds.min_x()) {
			for (int y = region.by0; y <= region.by1; ++y) {
				for (int z = region.bz0; z <= region.bz1; ++z) {
					seed_if_lit(region.bx0 - 1, y, z);
				}
			}
		}
		if (region.bx1 < bounds.max_x()) {
			for (int y = region.by0; y <= region.by1; ++y) {
				for (int z = region.bz0; z <= region.bz1; ++z) {
					seed_if_lit(region.bx1 + 1, y, z);
				}
			}
		}
		if (region.bz0 > bounds.min_z()) {
			for (int y = region.by0; y <= region.by1; ++y) {
				for (int x = region.bx0; x <= region.bx1; ++x) {
					seed_if_lit(x, y, region.bz0 - 1);
				}
			}
		}
		if (region.bz1 < bounds.max_z()) {
			for (int y = region.by0; y <= region.by1; ++y) {
				for (int x = region.bx0; x <= region.bx1; ++x) {
					seed_if_lit(x, y, region.bz1 + 1);
				}
			}
		}
		if (region.by0 > bounds.min_y()) {
			for (int z = region.bz0; z <= region.bz1; ++z) {
				for (int x = region.bx0; x <= region.bx1; ++x) {
					seed_if_lit(x, region.by0 - 1, z);
				}
			}
		}
		if (region.by1 < bounds.max_y()) {
			for (int z = region.bz0; z <= region.bz1; ++z) {
				for (int x = region.bx0; x <= region.bx1; ++x) {
					seed_if_lit(x, region.by1 + 1, z);
				}
			}
		}
	}

	const int stride_x = bounds.stride_x();
	const int stride_y = bounds.stride_y();
	const int stride_z = bounds.stride_z();
	const int decay_y = std::max(1, config.decay_per_step);
	const int decay_xz = std::max(decay_y, config.horizontal_decay_per_step);

	std::size_t head = 0u;
	while (head < queue.size()) {
		const std::size_t cur_idx = static_cast<std::size_t>(queue[head++]);
		const int cur_level = static_cast<int>(light_levels[cur_idx]);
		if (cur_level <= config.min_light_level) {
			continue;
		}

		const Vector3i cur_pos = bounds.from_index(cur_idx);

		auto try_push = [&](int nx, int ny, int nz, int delta_idx, int step_decay) {
			const int next_level = std::max(config.min_light_level, cur_level - step_decay);
			if (next_level <= config.min_light_level) {
				return;
			}
			if (nx < region.bx0 || nx > region.bx1 ||
			    ny < region.by0 || ny > region.by1 ||
			    nz < region.bz0 || nz > region.bz1) {
				return;
			}
			const std::size_t n_idx = static_cast<std::size_t>(static_cast<int32_t>(cur_idx) + delta_idx);
			const unsigned char next_u8 = static_cast<unsigned char>(next_level);
			if (next_u8 <= light_levels[n_idx]) {
				return;
			}
			if (is_cell_opaque(nx, ny, nz, n_idx)) {
				return;
			}
			light_levels[n_idx] = next_u8;
			queue.push_back(static_cast<int>(n_idx));
		};

		try_push(cur_pos.x + 1, cur_pos.y, cur_pos.z, stride_x, decay_xz);
		try_push(cur_pos.x - 1, cur_pos.y, cur_pos.z, -stride_x, decay_xz);
		try_push(cur_pos.x, cur_pos.y + 1, cur_pos.z, stride_y, decay_y);
		try_push(cur_pos.x, cur_pos.y - 1, cur_pos.z, -stride_y, decay_y);
		try_push(cur_pos.x, cur_pos.y, cur_pos.z + 1, stride_z, decay_xz);
		try_push(cur_pos.x, cur_pos.y, cur_pos.z - 1, -stride_z, decay_xz);
	}
}