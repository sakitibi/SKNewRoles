#pragma once

#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace godot {
    enum FlatBlockFlags : uint32_t {
        FLAT_BLOCK_FLAG_NONE = 0u,
        FLAT_BLOCK_FLAG_DIRT_PATH = 1u << 0,
        FLAT_BLOCK_FLAG_STAIR = 1u << 1,
    };

    struct FlatChunkBlockBuffer {
        std::vector<std::string> block_type_names;
        std::vector<uint32_t> type_offsets;       // 各ブロック種別の先頭インデックス（ブロック単位）
        std::vector<uint32_t> type_counts;        // 各ブロック種別のブロック数
        std::vector<uint32_t> type_flags;

        std::vector<uint32_t> block_type_ids;     // 各ブロックが属する種別ID
        std::vector<int32_t> grid_coords_xyz;
        std::vector<float> positions_xyz;

        std::vector<int32_t> stair_coords_xyz;

        uint32_t total_blocks = 0;

        template <typename ExtraHashT>
        static FlatChunkBlockBuffer build_from_categorized(
            const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
            const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks
        );
    };
}