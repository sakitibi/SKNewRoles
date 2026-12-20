#pragma once

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
    class ChunkBiomeQuery {
        public:
            static std::pair<int, int> calculate_chunk_coord(float x, float z, float chunk_size) {
                return {
                    static_cast<int>(std::floor(x / chunk_size)),
                    static_cast<int>(std::floor(z / chunk_size))
                };
            }

            static Dictionary get_chunk_block_biomes(
                const Vector3 &center_pos,
                float chunk_size,
                const HashMap<Vector2i, HashMap<Vector3, String>> &chunk_biome_data_map
            );
    };
}