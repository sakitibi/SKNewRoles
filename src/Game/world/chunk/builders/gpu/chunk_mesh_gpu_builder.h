#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include "../../mesh/chunk_mesh_builder.h"

namespace godot {

class ChunkMeshGpuBuilder {
    public:
        static bool is_compute_available();

        template <typename ExtraHashT>
        static bool try_build(
            RenderingDevice *rd,
            const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
            const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
            const Vector3i &chunk_origin,
            int chunk_size,
            const std::vector<Vector3i> &neighbor_opaque_positions,
            uint8_t loaded_neighbor_mask,
            PureChunkData &out_result
        );
    };
}