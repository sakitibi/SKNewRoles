#pragma once

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
    class ChunkRangeReplacer {
        public:
            static void replace_blocks_in_range(
                const Vector3 &min_pos,
                const Vector3 &max_pos,
                const String &target_block,
                float chunk_size,
                HashMap<Vector2i, HashMap<Vector3, String>> &persistent_overrides,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map
            );

            static void apply_overrides_to_chunk(
                const Vector2i &coord,
                const HashMap<Vector2i, HashMap<Vector3, String>> &persistent_overrides,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map
            );
    };
}