#include "chunk_loader_gpu.h"
#include "../builders/gpu/chunk_gpu_compute_helper.h"
#include "../../nbt/mca_parser.h"
#include <godot_cpp/variant/dictionary.hpp>
#include <cmath>

using namespace godot;

bool ChunkLoaderGpu::is_gpu_compute_available() {
    return ChunkGpuComputeHelper::is_gpu_compute_available();
}

bool ChunkLoaderGpu::try_load_chunk_gpu(RenderingDevice *rd, ChunkLoadData *data) {
    if (!rd || !data) {
        return false;
    }

    Dictionary chunk_data = MCAParser::parse_chunk(data->region_folder_path, data->coord.x, data->coord.y);
    if (chunk_data.is_empty()) {
        data->categorized_positions.clear();
        data->block_biomes.clear();
        data->has_data = true;
        return true;
    }

    HashMap<String, Vector<Vector3>> raw_positions = ChunkMeshBuilder::parse_chunk_positions(chunk_data);
    HashMap<String, Vector<Vector3>> filtered_positions;

    for (const KeyValue<String, Vector<Vector3>> &entry : raw_positions) {
        const Vector<Vector3> &pos_list = entry.value;
        uint32_t size = pos_list.size();
        if (size == 0) continue;

        Vector<Vector3> valid_positions;
        valid_positions.resize(size);
        uint32_t valid_count = 0;

        for (uint32_t i = 0; i < size; ++i) {
            const Vector3 &block_pos = pos_list[i];
            float world_y = data->base_y_position + block_pos.y;
            if (world_y >= data->min_height && world_y <= data->max_height) {
                valid_positions.set(valid_count++, block_pos);
            }
        }

        if (valid_count > 0) {
            valid_positions.resize(valid_count);
            filtered_positions[entry.key] = valid_positions;
        }
    }

    if (filtered_positions.is_empty()) {
        return false;
    }

    int chunk_origin_x = static_cast<int>(std::round(data->coord.x * data->chunk_size));
    int chunk_origin_y = static_cast<int>(std::round(data->base_y_position));
    int chunk_origin_z = static_cast<int>(std::round(data->coord.y * data->chunk_size));
    Vector3i chunk_origin(chunk_origin_x, chunk_origin_y, chunk_origin_z);
    int chunk_size_int = static_cast<int>(std::round(data->chunk_size));

    PureChunkData built;
    if (!ChunkGpuComputeHelper::try_build_chunk_data_gpu(
            rd,
            filtered_positions,
            chunk_origin,
            chunk_size_int,
            data->world_stair_blocks,
            data->stair_mutex,
            {},
            0u,
            built)) {
        return false;
    }

    data->categorized_positions = filtered_positions;
    data->built_data = std::move(built);
    data->has_data = true;
    return true;
}