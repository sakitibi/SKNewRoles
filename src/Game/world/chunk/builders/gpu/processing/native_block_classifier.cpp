#include "native_block_classifier.h"

#include <cctype>
#include <cmath>

namespace native_mesh {
    bool NativeBlockClassifier::is_dirt_path_id(const std::string &block_id) noexcept {
        return block_id == "minecraft:dirt_path" ||
            block_id.find("dirt_path") != std::string::npos ||
            block_id.find("DirtPath") != std::string::npos;
    }

    bool NativeBlockClassifier::is_stair_id(const std::string &block_id) noexcept {
        for (std::size_t i = 0; i + 4 < block_id.size(); ++i) {
            if (std::tolower(static_cast<unsigned char>(block_id[i])) == 's' &&
                std::tolower(static_cast<unsigned char>(block_id[i + 1])) == 't' &&
                std::tolower(static_cast<unsigned char>(block_id[i + 2])) == 'a' &&
                std::tolower(static_cast<unsigned char>(block_id[i + 3])) == 'i' &&
                std::tolower(static_cast<unsigned char>(block_id[i + 4])) == 'r') {
                return true;
            }
        }
        return false;
    }

    uint8_t NativeBlockClassifier::classify_block_flags(const std::string &block_id) noexcept {
        uint8_t flags = CELL_OCCUPIED;
        if (is_dirt_path_id(block_id)) {
            flags |= CELL_DIRT_PATH;
        }
        if (is_stair_id(block_id)) {
            flags |= CELL_STAIR;
        }
        return flags;
    }

    int32_t NativeBlockClassifier::round_float_to_i32(float value) noexcept {
        return static_cast<int32_t>(std::lround(value));
    }
}