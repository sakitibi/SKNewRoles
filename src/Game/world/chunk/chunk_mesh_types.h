#pragma once

#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstdint>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace godot {
    struct Vector3iHash {
        std::size_t operator()(const Vector3i &v) const noexcept {
            std::size_t h1 = static_cast<std::size_t>(v.x) * 73856093u;
            std::size_t h2 = static_cast<std::size_t>(v.y) * 19349663u;
            std::size_t h3 = static_cast<std::size_t>(v.z) * 83492791u;
            return h1 ^ h2 ^ h3;
        }
    };

    using NativeVector3iHash = Vector3iHash;
    using SharedWorldStairSet = std::unordered_set<Vector3i, Vector3iHash>;

    enum ChunkNeighborSide : uint8_t {
        CHUNK_NEIGHBOR_WEST = 1u << 0,
        CHUNK_NEIGHBOR_EAST = 1u << 1,
        CHUNK_NEIGHBOR_NORTH = 1u << 2,
        CHUNK_NEIGHBOR_SOUTH = 1u << 3
    };

    struct PureSurfaceData {
        Ref<Material> material;
        std::vector<Vector3> vertices;
        std::vector<Vector3> normals;
        std::vector<Vector2> uvs;
        std::vector<Color> colors;
        std::vector<int32_t> indices;
        int vertex_count = 0;
    };

    struct PureChunkData {
        std::unordered_map<std::string, std::vector<PureSurfaceData>> block_surfaces;
        PackedVector3Array collision_faces;
    };
}