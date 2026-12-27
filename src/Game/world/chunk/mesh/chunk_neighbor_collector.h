#pragma once

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstdint>
#include <vector>

namespace godot {
    class ChunkNeighborCollector {
        public:
            static std::vector<Vector3i> collect_adjacent_opaque_positions(
                const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                float chunk_size,
                const Vector2i &chunk_coord,
                uint8_t &loaded_neighbor_mask
            );
    };
}