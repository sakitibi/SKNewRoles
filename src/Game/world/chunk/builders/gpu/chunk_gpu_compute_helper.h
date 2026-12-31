#pragma once

#include "../../mesh/chunk_mesh_types.h"
#include "../../../nbt/nbt_types.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace godot {
    class ChunkGpuComputeHelper {
        public:
            static bool is_gpu_compute_available();
            static bool is_gpu_mesh_build_enabled();

            static bool try_parse_chunk_biomes_gpu(
                RenderingDevice *rd,
                const NBTCompound &chunk_nbt,
                int min_section_y,
                int max_section_y,
                std::unordered_map<Vector3i, std::string, Vector3iHash> &out_biomes
            );

            static bool try_build_chunk_data_gpu(
                RenderingDevice *rd,
                const HashMap<String, Vector<Vector3>> &categorized_positions,
                const Vector3i &chunk_origin,
                int chunk_size,
                const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
                const std::shared_ptr<std::mutex> &stair_mutex,
                const std::vector<Vector3i> &neighbor_opaque_positions,
                uint32_t loaded_neighbor_mask,
                PureChunkData &out_result,
                bool include_collision = true
            );
    };
}