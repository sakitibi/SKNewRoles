#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include "../mesh/chunk_mesh_builder.h"

namespace godot {
    class ChunkMeshCpuBuilder {
        public:
            struct BlockTask {
                const std::string *block_id;
                const std::vector<Vector3> *positions;
            };

            template <typename ExtraHashT>
            static PureChunkData build(
                const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
                const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::vector<Vector3i> &neighbor_opaque_positions,
                uint8_t loaded_neighbor_mask
            );
        };
}