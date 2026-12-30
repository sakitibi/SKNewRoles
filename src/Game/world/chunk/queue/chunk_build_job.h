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
    struct ChunkBuildJob {
        Vector3i chunk_coord;
        Vector3i chunk_origin;
        int chunk_size = 16;
        uint8_t loaded_neighbor_mask = 0;
        std::unordered_map<std::string, std::vector<Vector3>> native_categorized;
        std::unordered_set<Vector3i, Vector3iHash> extra_stair_blocks;
        std::vector<Vector3i> neighbor_opaque_positions;
    };

    struct ChunkBuildResult {
        Vector3i chunk_coord;
        PureChunkData data;
    };
}