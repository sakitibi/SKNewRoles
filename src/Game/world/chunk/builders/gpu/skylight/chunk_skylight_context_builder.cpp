#include "chunk_skylight_context_builder.h"
#include "../../mesh/chunk_mesh_processor.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>

using namespace godot;

namespace {
    constexpr uint64_t MAX_SKYLIGHT_CELLS = 262144u;

    void expand_bounds_only(
        const Vector3i &p,
        bool &has_any,
        int &min_x, int &max_x,
        int &min_y, int &max_y,
        int &min_z, int &max_z
    ) {
        if (!has_any) {
            min_x = max_x = p.x;
            min_y = max_y = p.y;
            min_z = max_z = p.z;
            has_any = true;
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

bool ChunkSkylightContextBuilder::has_neighbor_stairs(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const Vector3i &chunk_origin,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    if (!world_stair_blocks) {
        return false;
    }
    if (!stair_mutex) {
        return true;
    }

    bool has_positions = false;
    Vector3i min_pos;
    Vector3i max_pos;
    for (const auto &entry : categorized_positions) {
        for (int i = 0; i < entry.value.size(); ++i) {
            const Vector3 &pos = entry.value[i];
            Vector3i grid_pos(
                static_cast<int>(std::round(pos.x)),
                static_cast<int>(std::round(pos.y)),
                static_cast<int>(std::round(pos.z))
            );
            if (!has_positions) {
                min_pos = grid_pos;
                max_pos = grid_pos;
                has_positions = true;
            } else {
                min_pos.x = std::min(min_pos.x, grid_pos.x);
                min_pos.y = std::min(min_pos.y, grid_pos.y);
                min_pos.z = std::min(min_pos.z, grid_pos.z);
                max_pos.x = std::max(max_pos.x, grid_pos.x);
                max_pos.y = std::max(max_pos.y, grid_pos.y);
                max_pos.z = std::max(max_pos.z, grid_pos.z);
            }
        }
    }
    if (!has_positions) {
        return false;
    }

    const int min_x = chunk_origin.x + min_pos.x - 1;
    const int min_y = chunk_origin.y + min_pos.y - 1;
    const int min_z = chunk_origin.z + min_pos.z - 1;
    const int max_x = chunk_origin.x + max_pos.x + 1;
    const int max_y = chunk_origin.y + max_pos.y + 1;
    const int max_z = chunk_origin.z + max_pos.z + 1;

    std::lock_guard<std::mutex> lock(*stair_mutex);
    if (world_stair_blocks->empty()) {
        return false;
    }
    for (const Vector3i &stair_pos : *world_stair_blocks) {
        if (stair_pos.x >= min_x && stair_pos.x <= max_x &&
            stair_pos.y >= min_y && stair_pos.y <= max_y &&
            stair_pos.z >= min_z && stair_pos.z <= max_z) {
            return true;
        }
    }
    return false;
}

std::vector<Vector3i> ChunkSkylightContextBuilder::collect_extra_opaque_positions(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const Vector3i &chunk_origin,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    int chunk_size
) {
    std::vector<Vector3i> extra;
    for (const auto &entry : categorized_positions) {
        std::string b_id(entry.key.utf8().get_data());
        if (ChunkMeshProcessor::is_stair_id(b_id) ||
            ChunkMeshProcessor::is_dirt_path_id(b_id)) {
            for (int i = 0; i < entry.value.size(); ++i) {
                const Vector3 &pos = entry.value[i];
                extra.emplace_back(
                    chunk_origin.x + static_cast<int>(std::round(pos.x)),
                    chunk_origin.y + static_cast<int>(std::round(pos.y)),
                    chunk_origin.z + static_cast<int>(std::round(pos.z))
                );
            }
        }
    }

    if (world_stair_blocks && stair_mutex) {
        const int margin = 4;
        const int min_bound = -margin;
        const int max_bound = chunk_size + margin;
        std::lock_guard<std::mutex> lock(*stair_mutex);
        for (const Vector3i &wpos : *world_stair_blocks) {
            Vector3i local_pos = wpos - chunk_origin;
            if (local_pos.x >= min_bound && local_pos.x <= max_bound &&
                local_pos.z >= min_bound && local_pos.z <= max_bound) {
                extra.push_back(wpos);
            }
        }
    }

    return extra;
}

SkylightGrid ChunkSkylightContextBuilder::build_surface_skylight_grid(
    const FlatChunkBlockBuffer &flat,
    const std::vector<Vector3i> &extra_opaque_positions,
    const Vector3i &chunk_origin,
    int decay_per_step
) {
    SkylightGrid grid;
    grid.set_decay_per_step(decay_per_step);

    std::unordered_set<Vector3i, Vector3iHash> opaque_set;
    opaque_set.reserve(flat.total_blocks + extra_opaque_positions.size());

    int min_x = 0, max_x = 0;
    int min_y = 0, max_y = 0;
    int min_z = 0, max_z = 0;
    bool has_any = false;

    auto include_pos = [&](const Vector3i &p) {
        opaque_set.insert(p);
        expand_bounds_only(p, has_any, min_x, max_x, min_y, max_y, min_z, max_z);
    };

    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        Vector3i p(
            chunk_origin.x + flat.grid_coords_xyz[i * 3u],
            flat.grid_coords_xyz[i * 3u + 1u],
            chunk_origin.z + flat.grid_coords_xyz[i * 3u + 2u]
        );
        uint32_t type_id = flat.block_type_ids[i];
        uint32_t flags = type_id < flat.type_flags.size() ? flat.type_flags[type_id] : 0u;
        const uint32_t non_opaque_flags = FLAT_BLOCK_FLAG_DIRT_PATH | FLAT_BLOCK_FLAG_STAIR;
        if ((flags & non_opaque_flags) == 0u) {
            include_pos(p);
        } else {
            expand_bounds_only(p, has_any, min_x, max_x, min_y, max_y, min_z, max_z);
        }
    }
    for (const Vector3i &p : extra_opaque_positions) {
        include_pos(p);
    }

    if (has_any) {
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

        grid.set_bounds(
            Vector3i(b_min_x, b_min_y, b_min_z),
            Vector3i(b_max_x, b_max_y, b_max_z)
        );
    }

    grid.recompute([&opaque_set](const Vector3i &pos) {
        return opaque_set.find(pos) != opaque_set.end();
    });

    return grid;
}