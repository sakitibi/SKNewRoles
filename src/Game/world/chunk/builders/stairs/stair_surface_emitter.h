#pragma once

#include <unordered_map>
#include <vector>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstdint>
#include "../../../../../Blocks/block_mesh_cache.h"
#include "../../collision/block_collision_shape.h"
#include "../../mesh/chunk_mesh_builder.h"
#include "../../../cycle/skylight/skylight_grid.h"

namespace godot {
    class StairSurfaceEmitter {
        public:
            static void emit_surfaces(
                std::unordered_map<Material*, PureSurfaceData> &surface_map,
                const BlockMeshData &mesh_data,
                BlockShapeKind shape_kind,
                const std::vector<Vector3> &positions,
                const Vector3i &chunk_origin,
                const SkylightGrid *skylight_grid,
                int chunk_size,
                uint8_t loaded_neighbor_mask
            );
    };
}