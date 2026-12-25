#include "chunk_mesh_builder.h"

#include "../builders/chunk_biome_parser.h"
#include "../builders/chunk_data_parser.h"
#include "../builders/chunk_mesh_builder_new.h"
#include "../builders/chunk_node_applier.h"
#include "../builders/gpu/chunk_gpu_compute_helper.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <chrono>

using namespace godot;

ChunkMeshBuilder::ChunkMeshBuilder() {}
ChunkMeshBuilder::~ChunkMeshBuilder() {}

void ChunkMeshBuilder::_bind_methods() {}

bool ChunkMeshBuilder::is_gpu_compute_available() {
    return ChunkGpuComputeHelper::is_gpu_compute_available();
}

HashMap<String, Vector<Vector3>> ChunkMeshBuilder::parse_chunk_positions(
    const Dictionary &chunk_data,
    int min_section_y,
    int max_section_y
) {
    return ChunkDataParser::parse_chunk_positions(chunk_data, min_section_y, max_section_y);
}

std::unordered_map<Vector3i, std::string, Vector3iHash> ChunkMeshBuilder::parse_chunk_biomes(
    const NBTCompound &chunk_nbt,
    int min_section_y,
    int max_section_y
) {
    return ChunkBiomeParser::parse_chunk_biomes(chunk_nbt, min_section_y, max_section_y);
}

PureChunkData ChunkMeshBuilder::build_chunk_data_cpu(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask,
    bool include_collision
) {
    auto start_time = std::chrono::steady_clock::now();

    StairCoordSet local_neighbor_stairs;
    if (world_stair_blocks && stair_mutex) {
        const int min_x = chunk_origin.x - 1;
        const int max_x = chunk_origin.x + chunk_size;
        const int min_z = chunk_origin.z - 1;
        const int max_z = chunk_origin.z + chunk_size;

        std::lock_guard<std::mutex> lock(*stair_mutex);
        local_neighbor_stairs.reserve(world_stair_blocks->size() / 4 + 16);
        for (const Vector3i &w_pos : *world_stair_blocks) {
            if (w_pos.x < min_x || w_pos.x > max_x) continue;
            if (w_pos.z < min_z || w_pos.z > max_z) continue;

            local_neighbor_stairs.emplace(
                w_pos.x - chunk_origin.x,
                w_pos.y - chunk_origin.y,
                w_pos.z - chunk_origin.z
            );
        }
    }

    PureChunkData result = ChunkMeshBuilderNew::build_chunk_data_async(
        categorized_positions,
        local_neighbor_stairs,
        chunk_origin,
        chunk_size,
        neighbor_opaque_positions,
        loaded_neighbor_mask,
        include_collision
    );

    auto end_time = std::chrono::steady_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    UtilityFunctions::print(vformat("Chunk build time: %d ms", (int)duration_ms));

    return result;
}

PureChunkData ChunkMeshBuilder::build_chunk_data_async(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask,
    bool include_collision
) {
    if (ChunkGpuComputeHelper::is_gpu_compute_available()) {
        RenderingServer *rs = RenderingServer::get_singleton();
        RenderingDevice *rd = rs ? rs->create_local_rendering_device() : nullptr;
        if (rd) {
            PureChunkData gpu_result;
            bool ok = ChunkGpuComputeHelper::try_build_chunk_data_gpu(
                rd,
                categorized_positions,
                chunk_origin,
                chunk_size,
                world_stair_blocks,
                stair_mutex,
                neighbor_opaque_positions,
                loaded_neighbor_mask,
                gpu_result,
                include_collision
            );
            memdelete(rd);
            if (ok) {
                return gpu_result;
            }
        }
    }

    return build_chunk_data_cpu(
        categorized_positions,
        chunk_origin,
        chunk_size,
        world_stair_blocks,
        stair_mutex,
        neighbor_opaque_positions,
        loaded_neighbor_mask,
        include_collision
    );
}

void ChunkMeshBuilder::apply_chunk_data_to_node(Node3D *parent_node, const PureChunkData &built_data) {
    ChunkNodeApplier::apply_chunk_data_to_node(parent_node, built_data);
}