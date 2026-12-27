#include "chunk_override_store.h"
#include <algorithm>
#include <cmath>

using namespace godot;

void ChunkOverrideStore::apply_overrides_to_chunk(
    const Vector2i &coord,
    HashMap<Vector2i, HashMap<Vector3, String>> &persistent_block_overrides,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map
) {
    ChunkRangeReplacer::apply_overrides_to_chunk(
        coord,
        persistent_block_overrides,
        chunk_block_data_map
    );
}

void ChunkOverrideStore::replace_range(
    Node *owner_node,
    Node *&light_controller_ref,
    HashMap<Vector2i, Node3D *> &loaded_chunks,
    HashMap<Vector2i, HashMap<Vector3, String>> &persistent_block_overrides,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    const Vector3 &min_pos,
    const Vector3 &max_pos,
    const String &target_block,
    float chunk_size,
    float min_height,
    float max_height,
    const RebuildRequestFn &request_rebuild
) {
    ChunkRangeReplacer::replace_blocks_in_range(
        min_pos,
        max_pos,
        target_block,
        chunk_size,
        persistent_block_overrides,
        chunk_block_data_map
    );

    ChunkLightSync::mark_dirty_for_block_replace(
        owner_node,
        light_controller_ref,
        min_pos,
        max_pos,
        chunk_size,
        min_height,
        max_height
    );

    if (chunk_size > 0.0f) {
        const float min_x = std::min(min_pos.x, max_pos.x);
        const float max_x = std::max(min_pos.x, max_pos.x);
        const float min_z = std::min(min_pos.z, max_pos.z);
        const float max_z = std::max(min_pos.z, max_pos.z);

        const int min_cx = static_cast<int>(std::floor(min_x / chunk_size));
        const int max_cx = static_cast<int>(std::floor(max_x / chunk_size));
        const int min_cz = static_cast<int>(std::floor(min_z / chunk_size));
        const int max_cz = static_cast<int>(std::floor(max_z / chunk_size));

        for (int cz = min_cz; cz <= max_cz; ++cz) {
            for (int cx = min_cx; cx <= max_cx; ++cx) {
                const Vector2i coord(cx, cz);
                if (loaded_chunks.has(coord) && request_rebuild) {
                    request_rebuild(coord);
                }
            }
        }
    }

    ChunkLightSync::flush_skylight(owner_node, light_controller_ref, false);
}