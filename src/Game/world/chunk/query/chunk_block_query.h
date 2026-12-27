#pragma once

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>

namespace godot {
    class ChunkBlockQuery {
        public:
            static Vector2i to_chunk_coord(float x, float z, float chunk_size);

            static bool has_block_at(
                const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                const Vector3i &block_pos,
                float chunk_size,
                float base_y_position
            );

            static bool is_block_solid(
                const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                const Vector3i &block_pos,
                float chunk_size,
                float base_y_position
            );
    };
}