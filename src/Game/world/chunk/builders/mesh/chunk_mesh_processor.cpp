#include "chunk_mesh_processor.h"
#include "../gpu/processing/native_block_classifier.h"
#include "../chunk_mesh_cpu_builder.h"
#include "../gpu/chunk_mesh_gpu_builder.h"
#include "../stairs/stair_coord_hash.h"
#include "../../mesh/mesh_process_timer.h"

#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <chrono>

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
    MeshProcessTimer timer("[ChunkMeshProcessor] process_chunk_impl");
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

    if (gpu_compatible) {
        const auto gpu_start_time = std::chrono::steady_clock::now();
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

            const auto gpu_end_time = std::chrono::steady_clock::now();
            const auto gpu_duration_ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(gpu_end_time - gpu_start_time).count();
            if (gpu_succeeded) {
                UtilityFunctions::print(vformat(
                    "[ChunkMeshProcessor] GPU mesh generation completed in %d ms.",
                    static_cast<int>(gpu_duration_ms)
                ));
                return result;
            }

            UtilityFunctions::print(vformat(
                "[ChunkMeshProcessor] GPU mesh generation failed after %d ms; falling back to CPU.",
                static_cast<int>(gpu_duration_ms)
            ));
        }
    }

    const auto start_time = std::chrono::steady_clock::now();
	UtilityFunctions::print("[ChunkMeshProcessor] mesh generate using CPU.");
	result = ChunkMeshCpuBuilder::build<ExtraHashT>(
		native_categorized,
		extra_stair_blocks,
		chunk_origin,
		chunk_size,
		neighbor_opaque_positions,
		loaded_neighbor_mask
	);

	const auto end_time = std::chrono::steady_clock::now();
	const auto duration_ms =
		std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
	UtilityFunctions::print(vformat(
		"[ChunkMeshProcessor] Process Chunk CPU time: %d ms",
		static_cast<int>(duration_ms)
	));

    return result;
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