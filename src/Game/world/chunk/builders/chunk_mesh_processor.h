#pragma once

#include "gpu/flat_chunk_buffer.h"
#include "../../cycle/skylight/skylight_grid.h"
#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include "../../../../Blocks/block_mesh_cache.h"
#include "../mesh/chunk_mesh_builder.h"

namespace godot {
    class ChunkMeshProcessor {
        private:
            enum BlockCellFlags : uint8_t {
                CELL_EMPTY = 0,
                CELL_OCCUPIED = 1 << 0,
                CELL_DIRT_PATH = 1 << 1,
                CELL_STAIR = 1 << 2
            };

            template <typename ExtraHashT>
            static PureChunkData process_chunk_impl(
                const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
                const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::vector<Vector3i> &neighbor_opaque_positions,
                uint8_t loaded_neighbor_mask
            );

            template <typename ExtraHashT>
            static PureChunkData process_chunk_cpu(
                const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
                const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::vector<Vector3i> &neighbor_opaque_positions,
                uint8_t loaded_neighbor_mask
            );

            template <typename ExtraHashT>
            static bool try_process_chunk_gpu(
                RenderingDevice *rd,
                const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
                const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::vector<Vector3i> &neighbor_opaque_positions,
                uint8_t loaded_neighbor_mask,
                PureChunkData &out_result
            );

        public:
            struct BlockTask {
                const std::string *block_id;
                const std::vector<Vector3> *positions;
            };

            static bool is_gpu_compute_available();
            static Vector3i to_grid_pos(const Vector3 &v);
            static bool is_dirt_path_id(const std::string &block_id);
            static bool is_stair_id(const std::string &block_id);

            template <typename ExtraHashT>
            static PureChunkData process_chunk(
                const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
                const std::unordered_set<Vector3i, ExtraHashT> &extra_stair_blocks,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::vector<Vector3i> &neighbor_opaque_positions = {},
                uint8_t loaded_neighbor_mask = 0u
            );
    };
}