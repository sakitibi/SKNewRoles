#pragma once

#include <cstdint>
#include <string>

namespace native_mesh {
    enum BlockCellFlags : uint8_t {
        CELL_EMPTY = 0u,
        CELL_OCCUPIED = 1u << 0,
        CELL_DIRT_PATH = 1u << 1,
        CELL_STAIR = 1u << 2
    };

    struct NativeGridCoord {
        int32_t x = 0;
        int32_t y = 0;
        int32_t z = 0;

        bool operator==(const NativeGridCoord &other) const noexcept {
            return x == other.x && y == other.y && z == other.z;
        }
    };

    struct NativeGridCoordHash {
        std::size_t operator()(const NativeGridCoord &coord) const noexcept {
            const uint64_t h1 = static_cast<uint64_t>(static_cast<uint32_t>(coord.x)) * 73856093ULL;
            const uint64_t h2 = static_cast<uint64_t>(static_cast<uint32_t>(coord.y)) * 19349663ULL;
            const uint64_t h3 = static_cast<uint64_t>(static_cast<uint32_t>(coord.z)) * 83492791ULL;
            return static_cast<std::size_t>(h1 ^ h2 ^ h3);
        }
    };

    class NativeBlockClassifier {
        public:
            static bool is_dirt_path_id(const std::string &block_id) noexcept;
            static bool is_stair_id(const std::string &block_id) noexcept;
            static uint8_t classify_block_flags(const std::string &block_id) noexcept;

            static constexpr bool is_flags_opaque(uint8_t flags) noexcept {
                return (flags & CELL_OCCUPIED) != 0u &&
                    (flags & CELL_DIRT_PATH) == 0u &&
                    (flags & CELL_STAIR) == 0u;
            }

            static constexpr uint32_t hash_grid_pos(int32_t x, int32_t y, int32_t z) noexcept {
                return (static_cast<uint32_t>(x) * 73856093u) ^
                    (static_cast<uint32_t>(y) * 19349663u) ^
                    (static_cast<uint32_t>(z) * 83492791u);
            }

            static int32_t round_float_to_i32(float value) noexcept;
    };
}