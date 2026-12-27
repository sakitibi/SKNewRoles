#include "chunk_block_query.h"
#include <cmath>

using namespace godot;

Vector2i ChunkBlockQuery::to_chunk_coord(float x, float z, float chunk_size) {
    return Vector2i(
        static_cast<int>(std::floor(x / chunk_size)),
        static_cast<int>(std::floor(z / chunk_size))
    );
}

bool ChunkBlockQuery::has_block_at(
    const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    const Vector3i &block_pos,
    float chunk_size,
    float base_y_position
) {
    if (chunk_size <= 0.0f) {
        return false;
    }

    const Vector2i chunk_coord = to_chunk_coord(
        static_cast<float>(block_pos.x),
        static_cast<float>(block_pos.z),
        chunk_size
    );

    if (!chunk_block_data_map.has(chunk_coord)) {
        return false;
    }

    const HashMap<String, Vector<Vector3>> &block_map = chunk_block_data_map[chunk_coord];
    const int local_x = block_pos.x - static_cast<int>(std::round(chunk_coord.x * chunk_size));
    const int local_y = block_pos.y - static_cast<int>(std::round(base_y_position));
    const int local_z = block_pos.z - static_cast<int>(std::round(chunk_coord.y * chunk_size));

    for (const KeyValue<String, Vector<Vector3>> &kv : block_map) {
        const Vector<Vector3> &positions = kv.value;
        for (int i = 0; i < positions.size(); ++i) {
            const Vector3 &p = positions[i];
            if (static_cast<int>(std::round(p.x)) == local_x &&
                static_cast<int>(std::round(p.y)) == local_y &&
                static_cast<int>(std::round(p.z)) == local_z) {
                return true;
            }
        }
    }

    return false;
}

bool ChunkBlockQuery::is_block_solid(
    const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    const Vector3i &block_pos,
    float chunk_size,
    float base_y_position
) {
    return has_block_at(chunk_block_data_map, block_pos, chunk_size, base_y_position);
}