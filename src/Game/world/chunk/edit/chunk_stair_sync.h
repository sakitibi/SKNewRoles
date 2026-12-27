#pragma once

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <memory>
#include <mutex>
#include "../mesh/chunk_mesh_types.h"

namespace godot {
    class ChunkStairSync {
        public:
            static bool is_stair_block_name(const String &block_type);

            static void sync_chunk_stairs_to_world(
                const Vector2i &chunk_coord,
                float chunk_size,
                const HashMap<String, Vector<Vector3>> &positions,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex
            );
    };
}