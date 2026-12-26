#pragma once

#include "chunk_mesh_types.h"
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstdint>
#include <unordered_set>
#include <memory>
#include <mutex>
#include <vector>

namespace godot {
    using StairCoordSet = std::unordered_set<Vector3i, Vector3iHash>;

    class ChunkNativeMeshBuilder {
        public:
            static StairCoordSet collect_local_neighbor_stairs(
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex
            );

            static PureChunkData build_chunk_data_native(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex,
                const std::vector<Vector3i> &neighbor_opaque_positions = {},
                uint8_t loaded_neighbor_mask = 0u,
                bool include_collision = true,
                int64_t *out_duration_ms = nullptr
            );
    };
}