#include "chunk_stair_sync.h"
#include <cmath>

using namespace godot;

bool ChunkStairSync::is_stair_block_name(const String &block_type) {
    return block_type.to_lower().contains("stair");
}

void ChunkStairSync::sync_chunk_stairs_to_world(
    const Vector2i &chunk_coord,
    float chunk_size,
    const HashMap<String, Vector<Vector3>> &positions,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    if (!world_stair_blocks || !stair_mutex) return;

    int origin_x = static_cast<int>(std::floor(chunk_coord.x * chunk_size));
    int origin_z = static_cast<int>(std::floor(chunk_coord.y * chunk_size));
    int max_x = origin_x + static_cast<int>(std::floor(chunk_size));
    int max_z = origin_z + static_cast<int>(std::floor(chunk_size));

    std::lock_guard<std::mutex> lock(*stair_mutex);

    for (auto it = world_stair_blocks->begin(); it != world_stair_blocks->end(); ) {
        if (it->x >= origin_x && it->x < max_x && it->z >= origin_z && it->z < max_z) {
            it = world_stair_blocks->erase(it);
        } else {
            ++it;
        }
    }

    for (const KeyValue<String, Vector<Vector3>> &entry : positions) {
        if (!is_stair_block_name(entry.key)) continue;

        const Vector<Vector3> &pos_list = entry.value;
        for (int i = 0; i < pos_list.size(); ++i) {
            const Vector3 &p = pos_list[i];
            int wx = origin_x + static_cast<int>(std::floor(p.x));
            int wy = static_cast<int>(std::floor(p.y));
            int wz = origin_z + static_cast<int>(std::floor(p.z));
            world_stair_blocks->insert(Vector3i(wx, wy, wz));
        }
    }
}