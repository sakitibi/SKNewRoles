#include "native_surface_layout.h"

#include <algorithm>
#include <cmath>

namespace native_lighting {
    void NativeSurfaceBuffers::reserve_quads(std::size_t quad_count) {
        if (vertices.capacity() == 0 && quad_count > 0) {
            vertices.reserve(quad_count * 4);
            normals.reserve(quad_count * 4);
            uvs.reserve(quad_count * 4);
            colors.reserve(quad_count * 4);
            indices.reserve(quad_count * 6);
        }
    }

    void NativeSurfaceBuffers::append_quad(
        const std::array<NativeVec3, 4> &v,
        const NativeVec3 &normal,
        const std::array<NativeVec2, 4> &uv,
        const std::array<NativeColor, 4> &colors_in
    ) {
        const int32_t base_idx = vertex_count;
        for (int i = 0; i < 4; ++i) {
            vertices.push_back(v[i]);
            normals.push_back(normal);
            uvs.push_back(uv[i]);
            colors.push_back(colors_in[i]);
        }

        indices.push_back(base_idx + 0);
        indices.push_back(base_idx + 1);
        indices.push_back(base_idx + 2);
        indices.push_back(base_idx + 0);
        indices.push_back(base_idx + 2);
        indices.push_back(base_idx + 3);

        vertex_count += 4;
    }

    std::string strip_block_states(std::string_view block_id) {
        const std::size_t bracket_pos = block_id.find('[');
        if (bracket_pos == std::string_view::npos) {
            return std::string(block_id);
        }
        return std::string(block_id.substr(0, bracket_pos));
    }

    std::string strip_minecraft_prefix(std::string_view base_id) {
        constexpr std::string_view prefix = "minecraft:";
        if (base_id.rfind(prefix, 0) == 0) {
            return std::string(base_id.substr(prefix.size()));
        }
        return std::string(base_id);
    }

    bool is_dirt_path_id(std::string_view block_id) {
        return block_id == "minecraft:dirt_path" ||
            block_id.find("dirt_path") != std::string_view::npos ||
            block_id.find("DirtPath") != std::string_view::npos;
    }

    NativeGridPos to_grid_pos(float x, float y, float z) {
        return NativeGridPos{
            static_cast<int>(std::round(x)),
            static_cast<int>(std::round(y)),
            static_cast<int>(std::round(z))
        };
    }

    float compute_face_brightness(float sky_normalized, float min_brightness) {
        const float clamped_sky = std::clamp(sky_normalized, 0.0f, 1.0f);
        const float clamped_min = std::clamp(min_brightness, 0.0f, 1.0f);
        return clamped_min + (1.0f - clamped_min) * clamped_sky;
    }

    bool is_neighbor_occluding(
        const NativeGridPos &neighbor_pos,
        const std::unordered_set<NativeGridPos, NativeGridPosHash> &occupied_blocks,
        const std::unordered_set<NativeGridPos, NativeGridPosHash> &dirt_path_blocks,
        const std::unordered_set<NativeGridPos, NativeGridPosHash> &stair_blocks
    ) {
        return occupied_blocks.find(neighbor_pos) != occupied_blocks.end() &&
            dirt_path_blocks.find(neighbor_pos) == dirt_path_blocks.end() &&
            stair_blocks.find(neighbor_pos) == stair_blocks.end();
    }
}