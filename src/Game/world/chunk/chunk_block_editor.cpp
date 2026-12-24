#include "chunk_block_editor.h"
#include "builders/chunk_mesh_processor.h"
#include "chunk_mesh_builder.h"
#include "builders/chunk_node_applier.h"

#include <godot_cpp/variant/utility_functions.hpp>
#include <cmath>
#include <string>
#include <vector>

using namespace godot;

namespace {
    inline bool is_stair_block_name(const String &block_type) {
        return block_type.to_lower().contains("stair");
    }

    std::vector<Vector3i> collect_neighbor_opaque_positions(
        const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
        float chunk_size,
        const Vector2i &chunk_coord,
        uint8_t &loaded_neighbor_mask
    ) {
        std::vector<Vector3i> positions;
        loaded_neighbor_mask = 0u;
        const int size = static_cast<int>(std::floor(chunk_size));
        if (size <= 0) return positions;

        for (const KeyValue<Vector2i, HashMap<String, Vector<Vector3>>> &chunk : chunk_block_data_map) {
            const Vector2i delta = chunk.key - chunk_coord;
            const bool west_or_east = std::abs(delta.x) == 1 && delta.y == 0;
            const bool north_or_south = std::abs(delta.y) == 1 && delta.x == 0;
            if (!west_or_east && !north_or_south) continue;
            if (delta.x < 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_WEST;
            if (delta.x > 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_EAST;
            if (delta.y < 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_NORTH;
            if (delta.y > 0) loaded_neighbor_mask |= CHUNK_NEIGHBOR_SOUTH;

            const int origin_x = static_cast<int>(std::floor(chunk.key.x * chunk_size));
            const int origin_z = static_cast<int>(std::floor(chunk.key.y * chunk_size));
            for (const KeyValue<String, Vector<Vector3>> &type : chunk.value) {
                std::string block_id(type.key.utf8().get_data());
                if (ChunkMeshProcessor::is_stair_id(block_id) ||
                    ChunkMeshProcessor::is_dirt_path_id(block_id)) {
                    continue;
                }
                for (const Vector3 &pos : type.value) {
                    const int local_x = static_cast<int>(std::round(pos.x));
                    const int local_z = static_cast<int>(std::round(pos.z));
                    if (west_or_east && local_x != (delta.x < 0 ? size - 1 : 0)) continue;
                    if (north_or_south && local_z != (delta.y < 0 ? size - 1 : 0)) continue;
                    positions.emplace_back(
                        origin_x + local_x,
                        static_cast<int>(std::round(pos.y)),
                        origin_z + local_z
                    );
                }
            }
        }
        return positions;
    }

    void sync_chunk_stairs_to_world(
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
}

ChunkBlockEditor::ChunkBlockEditor() {}
ChunkBlockEditor::~ChunkBlockEditor() {}

void ChunkBlockEditor::_bind_methods() {
}

void ChunkBlockEditor::add_block_at_world_pos(
    HashMap<Vector2i, Node3D*> &loaded_chunks,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    float chunk_size,
    const Vector3 &world_pos,
    const String &block_type,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    int gx = Math::floor(world_pos.x);
    int gy = Math::floor(world_pos.y);
    int gz = Math::floor(world_pos.z);

    int chunk_x = static_cast<int>(std::floor((float)gx / chunk_size));
    int chunk_z = static_cast<int>(std::floor((float)gz / chunk_size));
    Vector2i target_coord(chunk_x, chunk_z);

    Vector3 local_block_pos(
        gx - (chunk_x * chunk_size) + 0.5f,
        gy + 0.5f,
        gz - (chunk_z * chunk_size) + 0.5f
    );

    if (!chunk_block_data_map.has(target_coord)) {
        chunk_block_data_map[target_coord] = HashMap<String, Vector<Vector3>>();
    }

    chunk_block_data_map[target_coord][block_type].push_back(local_block_pos);

    if (is_stair_block_name(block_type)) {
        sync_chunk_stairs_to_world(
            target_coord,
            chunk_size,
            chunk_block_data_map[target_coord],
            world_stair_blocks,
            stair_mutex
        );
    }

    rebuild_chunk_mesh(
        loaded_chunks,
        chunk_block_data_map,
        chunk_size,
        target_coord,
        world_stair_blocks,
        stair_mutex
    );

    int local_x = gx - (chunk_x * static_cast<int>(chunk_size));
    int local_z = gz - (chunk_z * static_cast<int>(chunk_size));
    int chunk_int = static_cast<int>(chunk_size);

    if (local_x == 0) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x - 1, chunk_z), world_stair_blocks, stair_mutex);
    } else if (local_x == chunk_int - 1) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x + 1, chunk_z), world_stair_blocks, stair_mutex);
    }

    if (local_z == 0) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x, chunk_z - 1), world_stair_blocks, stair_mutex);
    } else if (local_z == chunk_int - 1) {
        rebuild_chunk_mesh(loaded_chunks, chunk_block_data_map, chunk_size, Vector2i(chunk_x, chunk_z + 1), world_stair_blocks, stair_mutex);
    }
}

void ChunkBlockEditor::rebuild_chunk_mesh(
    HashMap<Vector2i, Node3D*> &loaded_chunks,
    HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
    float chunk_size,
    const Vector2i &chunk_coord,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex
) {
    if (!loaded_chunks.has(chunk_coord) || !chunk_block_data_map.has(chunk_coord)) return;

    Node3D *old_chunk_node = loaded_chunks[chunk_coord];
    HashMap<String, Vector<Vector3>> &positions = chunk_block_data_map[chunk_coord];

    Vector3i chunk_origin(
        static_cast<int>(std::floor(chunk_coord.x * chunk_size)),
        0,
        static_cast<int>(std::floor(chunk_coord.y * chunk_size))
    );

    uint8_t loaded_neighbor_mask = 0u;
    std::vector<Vector3i> neighbor_opaque_positions =
        collect_neighbor_opaque_positions(
            chunk_block_data_map,
            chunk_size,
            chunk_coord,
            loaded_neighbor_mask
        );

    PureChunkData new_built_data = ChunkMeshBuilder::build_chunk_data_async(
        positions,
        chunk_origin,
        static_cast<int>(std::floor(chunk_size)),
        world_stair_blocks,
        stair_mutex,
        neighbor_opaque_positions,
        loaded_neighbor_mask
    );

    Node3D *new_chunk_node = memnew(Node3D);
    new_chunk_node->set_name(vformat("Chunk_%d_%d", chunk_coord.x, chunk_coord.y));
    new_chunk_node->set_position(Vector3(chunk_coord.x * chunk_size, 0.0f, chunk_coord.y * chunk_size));

    ChunkNodeApplier::apply_chunk_data_to_node(new_chunk_node, new_built_data);

    if (old_chunk_node && old_chunk_node->get_parent()) {
        old_chunk_node->get_parent()->add_child(new_chunk_node);
        old_chunk_node->queue_free();
    }

    loaded_chunks[chunk_coord] = new_chunk_node;
}