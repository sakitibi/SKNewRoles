#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <unordered_set>
#include "../chunk_mesh_builder.h"

namespace godot {
    struct LocalStairCoordHash {
        std::size_t operator()(const Vector3i &v) const {
            std::size_t h1 = std::hash<int>()(v.x);
            std::size_t h2 = std::hash<int>()(v.y);
            std::size_t h3 = std::hash<int>()(v.z);
            return h1 ^ (h2 << 1) ^ (h3 << 2);
        }
    };

    using LocalStairSet = std::unordered_set<Vector3i, LocalStairCoordHash>;

    class ChunkMeshBuilderNew : public Object {
        GDCLASS(ChunkMeshBuilderNew, Object)

        protected:
            static void _bind_methods() {}

        public:
            ChunkMeshBuilderNew() {}
            ~ChunkMeshBuilderNew() {}

            static PureChunkData build_chunk_data_async(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const LocalStairSet &extra_stair_blocks
            );
    };
}