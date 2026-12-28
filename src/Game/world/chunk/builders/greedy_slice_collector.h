#pragma once

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include "../../../../Blocks/block_mesh_cache.h"
#include "../mesh/chunk_mesh_builder.h"
#include "surfaces/native_surface_layout.h"
#include "../../cycle/skylight/skylight_grid.h"

namespace godot {
    class GreedySliceCollector {
        public:
            static void emit_surfaces(
                std::unordered_map<Material*, PureSurfaceData> &surface_map,
                const BlockMeshData &mesh_data,
                const std::vector<Vector3> &positions,
                const Vector3i &chunk_origin,
                float height,
                const std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash> &occupied_blocks,
                const std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash> &dirt_path_blocks,
                const std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash> &stair_blocks,
                const SkylightGrid *skylight_grid,
                int chunk_size,
                uint8_t loaded_neighbor_mask
            );
    };
}