#pragma once

#include "../../mesh/chunk_mesh_types.h"
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace godot {
    class ChunkCategorizedConverter {
        public:
            static std::unordered_map<std::string, std::vector<Vector3>> to_native(
                const HashMap<String, Vector<Vector3>> &categorized_positions
            );

            static bool has_unsupported_blocks(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
                const Vector3i &chunk_origin,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex,
                String &out_reason
            );
    };
}