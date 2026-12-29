#include "gpu_chunk_skylight_builder.h"
#include "../../../../cycle/skylight/skylight_grid.h"
#include "../../../mesh/chunk_mesh_types.h"
#include <godot_cpp/variant/vector3i.hpp>
#include <algorithm>
#include <unordered_set>

using namespace godot;

namespace {
    constexpr uint64_t MAX_SKYLIGHT_CELLS = 262144u;

    void expand_bounds_only(
        const Vector3i &p,
        bool &has_any_block,
        int &min_x, int &max_x,
        int &min_y, int &max_y,
        int &min_z, int &max_z
    ) {
        if (!has_any_block) {
            min_x = max_x = p.x;
            min_y = max_y = p.y;
            min_z = max_z = p.z;
            has_any_block = true;
        } else {
            min_x = std::min(min_x, p.x);
            max_x = std::max(max_x, p.x);
            min_y = std::min(min_y, p.y);
            max_y = std::max(max_y, p.y);
            min_z = std::min(min_z, p.z);
            max_z = std::max(max_z, p.z);
        }
    }
}

PackedFloat32Array GpuChunkSkylightBuilder::build_block_skylight_values(
    const FlatChunkBlockBuffer &flat,
    const std::vector<Vector3i> &extra_opaque_positions,
    const Vector3i &chunk_origin
) {
    PackedFloat32Array skylight_values;
    skylight_values.resize(static_cast<int>(flat.total_blocks));
    if (flat.total_blocks == 0) {
        return skylight_values;
    }

    std::unordered_set<Vector3i, Vector3iHash> opaque_set;
    opaque_set.reserve(flat.total_blocks + extra_opaque_positions.size());

    int min_x = 0, max_x = 0;
    int min_y = 0, max_y = 0;
    int min_z = 0, max_z = 0;
    bool has_any_block = false;

    auto include_point = [&](const Vector3i &p) {
        opaque_set.insert(p);
        expand_bounds_only(p, has_any_block, min_x, max_x, min_y, max_y, min_z, max_z);
    };

    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        Vector3i p(
            chunk_origin.x + flat.grid_coords_xyz[i * 3u],
            chunk_origin.y + flat.grid_coords_xyz[i * 3u + 1u],
            chunk_origin.z + flat.grid_coords_xyz[i * 3u + 2u]
        );
        uint32_t type_id = flat.block_type_ids[i];
        uint32_t flags = type_id < flat.type_flags.size() ? flat.type_flags[type_id] : 0u;
        const uint32_t non_opaque_flags = FLAT_BLOCK_FLAG_DIRT_PATH | FLAT_BLOCK_FLAG_STAIR;
        if ((flags & non_opaque_flags) == 0u) {
            include_point(p);
        } else {
            expand_bounds_only(p, has_any_block, min_x, max_x, min_y, max_y, min_z, max_z);
        }
    }
    for (const Vector3i &p : extra_opaque_positions) {
        include_point(p);
    }

    SkylightGrid skylight_grid;
    skylight_grid.set_decay_per_step(1);

    if (has_any_block) {
        const int b_min_x = min_x;
        const int b_max_x = max_x;
        const int b_min_z = min_z;
        const int b_max_z = max_z;
        int b_min_y = -64;
        int b_max_y = std::max(320, max_y + 8);

        const uint64_t sx = static_cast<uint64_t>(static_cast<int64_t>(b_max_x) - static_cast<int64_t>(b_min_x) + 1);
        const uint64_t sz = static_cast<uint64_t>(static_cast<int64_t>(b_max_z) - static_cast<int64_t>(b_min_z) + 1);
        const uint64_t horiz_cells = std::max<uint64_t>(1u, sx * sz);
        const uint64_t max_allowed_sy = std::max<uint64_t>(1u, MAX_SKYLIGHT_CELLS / horiz_cells);

        const uint64_t current_sy = static_cast<uint64_t>(static_cast<int64_t>(b_max_y) - static_cast<int64_t>(b_min_y) + 1);
        if (current_sy > max_allowed_sy) {
            const int clamped_span_y = static_cast<int>(max_allowed_sy) - 1;
            b_max_y = std::min(max_y + 8, b_min_y + clamped_span_y);
            if (b_max_y < max_y + 2) {
                b_max_y = max_y + 2;
                b_min_y = std::max(-64, b_max_y - clamped_span_y);
            }
        }

        skylight_grid.set_bounds(
            Vector3i(b_min_x, b_min_y, b_min_z),
            Vector3i(b_max_x, b_max_y, b_max_z)
        );
    }

    skylight_grid.recompute([&opaque_set](const Vector3i &pos) {
        return opaque_set.find(pos) != opaque_set.end();
    });

    float *sky_ptr = skylight_values.ptrw();
    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        Vector3i p(
            chunk_origin.x + flat.grid_coords_xyz[i * 3u],
            chunk_origin.y + flat.grid_coords_xyz[i * 3u + 1u],
            chunk_origin.z + flat.grid_coords_xyz[i * 3u + 2u]
        );
        sky_ptr[i] = skylight_grid.get_skylight_normalized(p);
    }

    return skylight_values;
}