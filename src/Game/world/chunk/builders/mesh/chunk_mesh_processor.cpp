#include "chunk_mesh_processor.h"
#include "../gpu/processing/native_block_classifier.h"
#include "../chunk_mesh_cpu_builder.h"
#include "../gpu/chunk_mesh_gpu_builder.h"
#include "../gpu/gpu_mesh_build_mutex.h"
#include "../stairs/stair_coord_hash.h"
#include "../../mesh/mesh_process_timer.h"

#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>

using namespace godot;

bool ChunkMeshProcessor::is_gpu_compute_available() {
    return ChunkMeshGpuBuilder::is_compute_available();
}

Vector3i ChunkMeshProcessor::to_grid_pos(const Vector3 &v) {
    return Vector3i(
        native_mesh::NativeBlockClassifier::round_float_to_i32(v.x),
        native_mesh::NativeBlockClassifier::round_float_to_i32(v.y),
        native_mesh::NativeBlockClassifier::round_float_to_i32(v.z)
    );
}

bool ChunkMeshProcessor::is_dirt_path_id(const std::string &block_id) {
    return native_mesh::NativeBlockClassifier::is_dirt_path_id(block_id);
}

bool ChunkMeshProcessor::is_stair_id(const std::string &block_id) {
    return native_mesh::NativeBlockClassifier::is_stair_id(block_id);
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk_impl(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask
) {
    PureChunkData result;
    if (native_categorized.empty()) {
        return result;
    }

    bool gpu_compatible = extra_stair_blocks == nullptr || extra_stair_blocks->empty();
    for (const auto &entry : native_categorized) {
        if (native_mesh::NativeBlockClassifier::is_dirt_path_id(entry.first) ||
            native_mesh::NativeBlockClassifier::is_stair_id(entry.first)) {
            gpu_compatible = false;
            break;
        }
    }

    if (!gpu_compatible) {
        return ChunkMeshCpuBuilder::build<ExtraHashT>(
            native_categorized,
            extra_stair_blocks,
            chunk_origin,
            chunk_size,
            neighbor_opaque_positions,
            loaded_neighbor_mask
        );
    }

    MeshProcessTimer gpu_slot_wait_timer("[ChunkMeshProcessor] GPU mesh slot wait");
    std::lock_guard<std::mutex> gpu_mesh_lock(get_gpu_mesh_build_mutex());
    gpu_slot_wait_timer.finish();
    MeshProcessTimer gpu_timer("[ChunkMeshProcessor] GPU compute attempt");
    RenderingServer *rs = RenderingServer::get_singleton();
    RenderingDevice *rd = rs ? rs->create_local_rendering_device() : nullptr;
    if (rd) {
        const bool gpu_succeeded = ChunkMeshGpuBuilder::try_build<ExtraHashT>(
            rd,
            native_categorized,
            extra_stair_blocks,
            chunk_origin,
            chunk_size,
            neighbor_opaque_positions,
            loaded_neighbor_mask,
            result
        );
        memdelete(rd);

        if (gpu_succeeded) {
            return result;
        }
    }

    return ChunkMeshCpuBuilder::build<ExtraHashT>(
        native_categorized,
        extra_stair_blocks,
        chunk_origin,
        chunk_size,
        neighbor_opaque_positions,
        loaded_neighbor_mask
    );
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> &extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask
) {
    return process_chunk_impl<ExtraHashT>(
        native_categorized,
        &extra_stair_blocks,
        chunk_origin,
        chunk_size,
        neighbor_opaque_positions,
        loaded_neighbor_mask
    );
}

template PureChunkData ChunkMeshProcessor::process_chunk<Vector3iHash>(
    const std::unordered_map<std::string, std::vector<Vector3>> &,
    const std::unordered_set<Vector3i, Vector3iHash> &,
    const Vector3i &,
    int,
    const std::vector<Vector3i> &,
    uint8_t
);