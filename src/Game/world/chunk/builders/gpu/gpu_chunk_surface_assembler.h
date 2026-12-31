#pragma once

#include "../../mesh/chunk_mesh_types.h"
#include "../../../cycle/skylight/skylight_grid.h"
#include "flat_chunk_buffer.h"
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstdint>
#include <vector>

namespace godot {
    class GpuChunkSurfaceAssembler {
        public:
            static bool assemble_chunk_data(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const FlatChunkBlockBuffer &flat,
                const std::vector<Vector3> &vertices,
                const std::vector<Vector3> &normals,
                const std::vector<Vector2> &uvs,
                const std::vector<Color> &colors,
                const std::vector<int32_t> &indices,
                const std::vector<uint32_t> &type_ids,
                const std::vector<uint32_t> &face_indices,
                PureChunkData &out_result,
                const SkylightGrid *skylight_grid,
                const Vector3i &chunk_origin,
                int chunk_size,
                uint8_t loaded_neighbor_mask,
                bool include_collision = true,
                const HashMap<String, String> &registry_map = {}
            );
    };
}