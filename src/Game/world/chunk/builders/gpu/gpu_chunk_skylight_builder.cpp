#include "gpu_chunk_skylight_builder.h"
#include "../../../cycle/skylight_grid.h"
#include <godot_cpp/variant/vector3i.hpp>
#include <algorithm>
#include <unordered_set>

using namespace godot;

PackedFloat32Array GpuChunkSkylightBuilder::build_block_skylight_values(const FlatChunkBlockBuffer &flat) {
    PackedFloat32Array skylight_values;
    skylight_values.resize(static_cast<int>(flat.total_blocks));
    if (flat.total_blocks == 0) {
        return skylight_values;
    }

    std::unordered_set<Vector3i, Vector3iHash> opaque_set;
    opaque_set.reserve(flat.total_blocks);

    int min_x = 0, max_x = 15;
    int min_y = -64, max_y = 320;
    int min_z = 0, max_z = 15;
    bool has_any_block = false;

    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        Vector3i p(
            flat.grid_coords_xyz[i * 3u],
            flat.grid_coords_xyz[i * 3u + 1u],
            flat.grid_coords_xyz[i * 3u + 2u]
        );
        opaque_set.insert(p);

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

    SkylightGrid skylight_grid;
    skylight_grid.set_decay_per_step(2);
    if (has_any_block) {
        skylight_grid.set_bounds(
            Vector3i(min_x - 1, min_y - 1, min_z - 1),
            Vector3i(max_x + 1, max_y + 1, max_z + 1)
        );
    }
    skylight_grid.recompute([&opaque_set](const Vector3i &pos) {
        return opaque_set.find(pos) != opaque_set.end();
    });

    float *sky_ptr = skylight_values.ptrw();
    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        Vector3i p(
            flat.grid_coords_xyz[i * 3u],
            flat.grid_coords_xyz[i * 3u + 1u],
            flat.grid_coords_xyz[i * 3u + 2u]
        );
        sky_ptr[i] = skylight_grid.get_skylight_normalized(p);
    }

    return skylight_values;
}