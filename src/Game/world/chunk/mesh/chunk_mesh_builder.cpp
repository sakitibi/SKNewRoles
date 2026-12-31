#include "chunk_mesh_builder.h"
#include "chunk_native_mesh_builder.h"

#include "../builders/chunk_biome_parser.h"
#include "../builders/chunk_data_parser.h"
#include "../builders/mesh/chunk_mesh_builder_new.h"
#include "../builders/chunk_node_applier.h"
#include "../builders/gpu/chunk_gpu_compute_helper.h"
#include "mesh_process_timer.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

namespace {
    int get_total_block_count(const HashMap<String, Vector<Vector3>> &categorized_positions) {
        int total_blocks = 0;
        for (const KeyValue<String, Vector<Vector3>> &entry : categorized_positions) {
            total_blocks += entry.value.size();
        }
        return total_blocks;
    }

    PureChunkData build_chunk_data_cpu_impl(
        const HashMap<String, Vector<Vector3>> &categorized_positions,
        const Vector3i &chunk_origin,
        int chunk_size,
        const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
        const std::shared_ptr<std::mutex> &stair_mutex,
        const std::vector<Vector3i> &neighbor_opaque_positions,
        uint8_t loaded_neighbor_mask,
        bool include_collision
    ) {
        return ChunkNativeMeshBuilder::build_chunk_data_native(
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
}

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
    if (chunk_size <= 0 || categorized_positions.is_empty()) {
        return PureChunkData{};
    }

    MeshProcessTimer timer("[ChunkMeshBuilder] build_chunk_data_cpu");
    return build_chunk_data_cpu_impl(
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
    if (chunk_size <= 0 || categorized_positions.is_empty()) {
        return PureChunkData{};
    }

    const int total_blocks = get_total_block_count(categorized_positions);
    if (total_blocks <= 0) {
        return PureChunkData{};
    }

    MeshProcessTimer timer("[ChunkMeshBuilder] build_chunk_data_async");
    if (ChunkGpuComputeHelper::is_gpu_mesh_build_enabled() &&
        ChunkGpuComputeHelper::is_gpu_compute_available()) {
        MeshProcessTimer gpu_timer("[ChunkMeshBuilder] GPU compute attempt");
        RenderingServer *rs = RenderingServer::get_singleton();
        RenderingDevice *rd = nullptr;
        {
            MeshProcessTimer device_create_timer("[ChunkMeshBuilder] RenderingDevice creation");
            rd = rs ? rs->create_local_rendering_device() : nullptr;
        }
        bool ok = false;
        PureChunkData gpu_result;
        if (rd != nullptr) {
            ok = ChunkGpuComputeHelper::try_build_chunk_data_gpu(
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
            {
                MeshProcessTimer device_destroy_timer("[ChunkMeshBuilder] RenderingDevice destruction");
                memdelete(rd);
            }
        } else {
            UtilityFunctions::push_warning(vformat(
                "[ChunkMeshBuilder] Could not create a local RenderingDevice: coord=(%d, %d)",
                chunk_origin.x,
                chunk_origin.z
            ));
        }

        if (ok) {
            return gpu_result;
        }

        UtilityFunctions::print(vformat(
            "[ChunkMeshBuilder] GPU mesh path failed; falling back to CPU: coord=(%d, %d), blocks=%d",
            chunk_origin.x,
            chunk_origin.z,
            total_blocks
        ));
    }

    return build_chunk_data_cpu_impl(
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
    if (parent_node == nullptr) {
        return;
    }
    ChunkNodeApplier::apply_chunk_data_to_node(parent_node, built_data);
}