#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <string>
#include <string_view>
#include <vector>

namespace native_lighting {
    struct NativeVec3 {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
    };

    struct NativeVec2 {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct NativeColor {
        float r = 1.0f;
        float g = 1.0f;
        float b = 1.0f;
        float a = 1.0f;
    };

    struct NativeGridPos {
        int x = 0;
        int y = 0;
        int z = 0;

        bool operator==(const NativeGridPos &other) const noexcept {
            return x == other.x && y == other.y && z == other.z;
        }
    };

    struct NativeGridPosHash {
        std::size_t operator()(const NativeGridPos &p) const noexcept {
            const std::size_t h1 = std::hash<int>{}(p.x);
            const std::size_t h2 = std::hash<int>{}(p.y);
            const std::size_t h3 = std::hash<int>{}(p.z);
            return h1 ^ (h2 * 0x9e3779b9u + (h1 << 6) + (h1 >> 2)) ^
                (h3 * 0x85ebca6bu + (h2 << 4) + (h2 >> 2));
        }
    };

    struct NativeQuad {
        std::array<NativeVec3, 4> vertices{};
        NativeVec3 normal{};
        std::array<NativeVec2, 4> uvs{};
        int material_slot = 0;
    };

    struct NativeSurfaceBuffers {
        std::vector<NativeVec3> vertices;
        std::vector<NativeVec3> normals;
        std::vector<NativeVec2> uvs;
        std::vector<NativeColor> colors;
        std::vector<int32_t> indices;
        int vertex_count = 0;

        void reserve_quads(std::size_t quad_count);
        void append_quad(
            const std::array<NativeVec3, 4> &v,
            const NativeVec3 &normal,
            const std::array<NativeVec2, 4> &uv,
            const std::array<NativeColor, 4> &colors
        );
    };

    std::string strip_block_states(std::string_view block_id);

    std::string strip_minecraft_prefix(std::string_view base_id);

    bool is_dirt_path_id(std::string_view block_id);

    NativeGridPos to_grid_pos(float x, float y, float z);

    float compute_face_brightness(float sky_normalized, float min_brightness);

    bool is_neighbor_occluding(
        const NativeGridPos &neighbor_pos,
        const std::unordered_set<NativeGridPos, NativeGridPosHash> &occupied_blocks,
        const std::unordered_set<NativeGridPos, NativeGridPosHash> &dirt_path_blocks,
        const std::unordered_set<NativeGridPos, NativeGridPosHash> &stair_blocks
    );
}