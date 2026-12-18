#include "flat_chunk_buffer.h"
#include "chunk_mesh_processor.h"
#include "stair_coord_hash.h"
#include <cmath>

using namespace godot;

template <typename ExtraHashT>
FlatChunkBlockBuffer FlatChunkBlockBuffer::build_from_categorized(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks
) {
    FlatChunkBlockBuffer out;
    if (native_categorized.empty()) {
        return out;
    }

    uint32_t block_sum = 0;
    for (const auto &pair : native_categorized) {
        block_sum += static_cast<uint32_t>(pair.second.size());
    }
    out.total_blocks = block_sum;

    const size_t type_count = native_categorized.size();
    out.block_type_names.reserve(type_count);
    out.type_offsets.reserve(type_count);
    out.type_counts.reserve(type_count);
    out.type_flags.reserve(type_count);

    out.block_type_ids.reserve(block_sum);
    out.grid_coords_xyz.reserve(static_cast<size_t>(block_sum) * 3u);
    out.positions_xyz.reserve(static_cast<size_t>(block_sum) * 3u);

    uint32_t current_offset = 0;
    uint32_t type_id = 0;

    for (const auto &pair : native_categorized) {
        const std::string &block_id = pair.first;
        const std::vector<Vector3> &positions = pair.second;
        const uint32_t count = static_cast<uint32_t>(positions.size());

        uint32_t flags = FLAT_BLOCK_FLAG_NONE;
        if (ChunkMeshProcessor::is_dirt_path_id(block_id)) {
            flags |= FLAT_BLOCK_FLAG_DIRT_PATH;
        }
        if (ChunkMeshProcessor::is_stair_id(block_id)) {
            flags |= FLAT_BLOCK_FLAG_STAIR;
        }

        out.block_type_names.push_back(block_id);
        out.type_offsets.push_back(current_offset);
        out.type_counts.push_back(count);
        out.type_flags.push_back(flags);

        for (const Vector3 &pos : positions) {
            Vector3i gpos = ChunkMeshProcessor::to_grid_pos(pos);
            out.block_type_ids.push_back(type_id);

            out.grid_coords_xyz.push_back(static_cast<int32_t>(gpos.x));
            out.grid_coords_xyz.push_back(static_cast<int32_t>(gpos.y));
            out.grid_coords_xyz.push_back(static_cast<int32_t>(gpos.z));

            out.positions_xyz.push_back(static_cast<float>(pos.x));
            out.positions_xyz.push_back(static_cast<float>(pos.y));
            out.positions_xyz.push_back(static_cast<float>(pos.z));

            if ((flags & FLAT_BLOCK_FLAG_STAIR) != 0u) {
                out.stair_coords_xyz.push_back(static_cast<int32_t>(gpos.x));
                out.stair_coords_xyz.push_back(static_cast<int32_t>(gpos.y));
                out.stair_coords_xyz.push_back(static_cast<int32_t>(gpos.z));
            }
        }

        current_offset += count;
        ++type_id;
    }

    if (extra_stair_blocks != nullptr && !extra_stair_blocks->empty()) {
        out.stair_coords_xyz.reserve(out.stair_coords_xyz.size() + extra_stair_blocks->size() * 3u);
        for (const Vector3i &extra_pos : *extra_stair_blocks) {
            out.stair_coords_xyz.push_back(static_cast<int32_t>(extra_pos.x));
            out.stair_coords_xyz.push_back(static_cast<int32_t>(extra_pos.y));
            out.stair_coords_xyz.push_back(static_cast<int32_t>(extra_pos.z));
        }
    }

    return out;
}

template FlatChunkBlockBuffer FlatChunkBlockBuffer::build_from_categorized<LocalStairCoordHash>(
    const std::unordered_map<std::string, std::vector<Vector3>> &,
    const std::unordered_set<Vector3i, LocalStairCoordHash> *
);