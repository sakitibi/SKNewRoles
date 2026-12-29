#pragma once

#include "../../../mesh/chunk_mesh_types.h"
#include "../../../../cycle/skylight/skylight_grid.h"
#include "../flat_chunk_buffer.h"
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <memory>
#include <mutex>
#include <vector>

namespace godot {
    class ChunkSkylightContextBuilder {
        public:
            static bool has_neighbor_stairs(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const Vector3i &chunk_origin,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex
            );

            static std::vector<Vector3i> collect_extra_opaque_positions(
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const Vector3i &chunk_origin,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex,
                int chunk_size = 16
            );

            static SkylightGrid build_surface_skylight_grid(
                const FlatChunkBlockBuffer &flat,
                const std::vector<Vector3i> &extra_opaque_positions,
                const Vector3i &chunk_origin,
                int decay_per_step = 1
            );
    };
}