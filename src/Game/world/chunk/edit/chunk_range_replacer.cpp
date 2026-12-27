#include "chunk_range_replacer.h"
#include "../query/chunk_biome_query.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>

using namespace godot;

void ChunkRangeReplacer::replace_blocks_in_range(
    const Vector3 &min_pos,
    const Vector3 &max_pos,
    const String &target_block,
    float chunk_size,
    HashMap<Vector2i, HashMap<Vector3, String>> &persistent_overrides,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map
) {
    if (target_block.is_empty() || chunk_size <= 0.0f) {
        return;
    }

    const int min_x = static_cast<int>(std::floor(std::min(min_pos.x, max_pos.x)));
    const int max_x = static_cast<int>(std::floor(std::max(min_pos.x, max_pos.x)));
    const int min_y = static_cast<int>(std::floor(std::min(min_pos.y, max_pos.y)));
    const int max_y = static_cast<int>(std::floor(std::max(min_pos.y, max_pos.y)));
    const int min_z = static_cast<int>(std::floor(std::min(min_pos.z, max_pos.z)));
    const int max_z = static_cast<int>(std::floor(std::max(min_pos.z, max_pos.z)));

    std::unordered_set<int64_t> touched_chunk_keys;

    for (int x = min_x; x <= max_x; ++x) {
        for (int z = min_z; z <= max_z; ++z) {
            auto [nx, nz] = ChunkBiomeQuery::calculate_chunk_coord(
                static_cast<float>(x),
                static_cast<float>(z),
                chunk_size
            );
            const Vector2i chunk_coord(nx, nz);
            HashMap<Vector3, String> &override_map = persistent_overrides[chunk_coord];

            for (int y = min_y; y <= max_y; ++y) {
                const Vector3 block_pos(
                    static_cast<float>(x),
                    static_cast<float>(y),
                    static_cast<float>(z)
                );
                override_map[block_pos] = target_block;
            }

            const int64_t packed_key = (static_cast<int64_t>(nx) << 32) ^ static_cast<uint32_t>(nz);
            touched_chunk_keys.insert(packed_key);
        }
    }

    for (int64_t packed_key : touched_chunk_keys) {
        const int nx = static_cast<int>(packed_key >> 32);
        const int nz = static_cast<int>(static_cast<uint32_t>(packed_key));
        apply_overrides_to_chunk(Vector2i(nx, nz), persistent_overrides, chunk_block_data_map);
    }
}

void ChunkRangeReplacer::apply_overrides_to_chunk(
    const Vector2i &coord,
    const HashMap<Vector2i, HashMap<Vector3, String>> &persistent_overrides,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map
) {
    const HashMap<Vector3, String> *override_map = persistent_overrides.getptr(coord);
    if (!override_map || override_map->is_empty()) {
        return;
    }

    HashMap<String, Vector<Vector3>> *block_map = chunk_block_data_map.getptr(coord);
    if (!block_map) {
        return;
    }

    for (KeyValue<String, Vector<Vector3>> &kv : *block_map) {
        Vector<Vector3> &positions = kv.value;
        for (int64_t i = positions.size() - 1; i >= 0; --i) {
            if (override_map->has(positions[i])) {
                positions.remove_at(i);
            }
        }
    }

    for (const KeyValue<Vector3, String> &entry : *override_map) {
        const Vector3 &pos = entry.key;
        const String &block_type = entry.value;
        Vector<Vector3> &target_positions = (*block_map)[block_type];
        if (!target_positions.has(pos)) {
            target_positions.push_back(pos);
        }
    }
}