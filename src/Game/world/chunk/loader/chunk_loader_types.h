#pragma once

#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <unordered_set>
#include <vector>
#include "../mesh/chunk_mesh_builder.h"

namespace godot {
    struct WorldGridCoordHash {
        std::size_t operator()(const Vector3i &v) const {
            std::size_t h1 = std::hash<int>()(v.x);
            std::size_t h2 = std::hash<int>()(v.y);
            std::size_t h3 = std::hash<int>()(v.z);
            return h1 ^ (h2 << 1) ^ (h3 << 2);
        }
    };

    using WorldStairSet = std::unordered_set<Vector3i, WorldGridCoordHash>;

    struct ChunkLoadData {
        Vector2i coord;
        String region_folder_path;
        float chunk_size = 16.0f;

        // チャンク相対高度
        float chunk_height = 0.0f;
        float base_y_position = 0.0f;  // 基準Y座標

        // ワールド絶対高度制限
        float min_height = -64.0f;     // ワールド全体の最小Y座標
        float max_height = 320.0f;     // ワールド全体の最大Y座標

        HashMap<String, Vector<Vector3>> categorized_positions;
        HashMap<Vector3, String> block_biomes;
        PackedVector3Array collision_faces;

        std::shared_ptr<SharedWorldStairSet> world_stair_blocks;
        std::shared_ptr<std::mutex> stair_mutex;

        std::vector<Vector3i> neighbor_opaque_positions;
        uint32_t loaded_neighbor_mask = 0u;

        PureChunkData built_data;
        bool has_data = false;
        bool is_initial_load = false;
    };
}