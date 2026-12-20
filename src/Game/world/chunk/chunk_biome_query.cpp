#include "chunk_biome_query.h"

using namespace godot;

Dictionary ChunkBiomeQuery::get_chunk_block_biomes(
    const Vector3 &center_pos,
    float chunk_size,
    const HashMap<Vector2i, HashMap<Vector3, String>> &chunk_biome_data_map
) {
    Dictionary result;
    if (chunk_size <= 0.0f) {
        return result;
    }

    auto [native_x, native_z] = calculate_chunk_coord(center_pos.x, center_pos.z, chunk_size);
    const Vector2i target_coord(native_x, native_z);

    const HashMap<Vector3, String> *biome_map = chunk_biome_data_map.getptr(target_coord);
    if (!biome_map) {
        return result;
    }

    for (const KeyValue<Vector3, String> &entry : *biome_map) {
        result[entry.key] = entry.value;
    }

    return result;
}