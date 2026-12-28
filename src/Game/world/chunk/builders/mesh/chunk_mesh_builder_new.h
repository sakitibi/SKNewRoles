#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <unordered_set>
#include <vector>
#include "../../mesh/chunk_mesh_builder.h"

namespace godot {
    using StairCoordSet = std::unordered_set<Vector3i, Vector3iHash>;

    class ChunkMeshBuilderNew : public Object {
        GDCLASS(ChunkMeshBuilderNew, Object)

        protected:
            static void _bind_methods() {}

        public:
            ChunkMeshBuilderNew() {}
            ~ChunkMeshBuilderNew() {}

            static PureChunkData build_chunk_data_async(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const StairCoordSet &extra_stair_blocks,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::vector<Vector3i> &neighbor_opaque_positions = {},
                uint8_t loaded_neighbor_mask = 0u,
                bool include_collision = true
            );
    };
}