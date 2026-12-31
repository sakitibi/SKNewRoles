#include "chunk_gpu_compute_helper.h"
#include "chunk_categorized_converter.h"
#include "chunk_occupancy_hash_builder.h"
#include "face_cull/chunk_face_cull_dispatcher.h"
#include "skylight/chunk_skylight_context_builder.h"
#include "flat_chunk_buffer.h"
#include "skylight/gpu_chunk_skylight_builder.h"
#include "gpu_chunk_surface_assembler.h"
#include "gpu_mesh_build_mutex.h"
#include "../../../cycle/skylight/skylight_grid.h"
#include "../../mesh/mesh_process_timer.h"

#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <atomic>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

using namespace godot;

namespace {
    std::atomic<bool> gpu_mesh_build_enabled{true};
}

bool ChunkGpuComputeHelper::is_gpu_compute_available() {
    static std::once_flag availability_check;
    static bool available = false;
    std::call_once(availability_check, []() {
        RenderingServer *rs = RenderingServer::get_singleton();
        if (!rs) {
            return;
        }

        RenderingDevice *rd = rs->create_local_rendering_device();
        if (rd) {
            available = true;
            memdelete(rd);
        }
    });
    return available;
}

bool ChunkGpuComputeHelper::is_gpu_mesh_build_enabled() {
    return gpu_mesh_build_enabled.load();
}

bool ChunkGpuComputeHelper::try_parse_chunk_biomes_gpu(
    RenderingDevice *rd,
    const NBTCompound &chunk_nbt,
    int min_section_y,
    int max_section_y,
    std::unordered_map<Vector3i, std::string, Vector3iHash> &out_biomes
) {
    (void)rd;
    (void)chunk_nbt;
    (void)min_section_y;
    (void)max_section_y;
    (void)out_biomes;
    return false;
}

bool ChunkGpuComputeHelper::try_build_chunk_data_gpu(
    RenderingDevice *rd,
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint32_t loaded_neighbor_mask,
    PureChunkData &out_result,
    bool include_collision
) {
    const auto log_failure = [&](const String &reason) {
        UtilityFunctions::push_warning(
            vformat(
                "[ChunkGpuComputeHelper] GPU mesh attempt failed: %s, origin=(%d, %d, %d)",
                reason,
                chunk_origin.x,
                chunk_origin.y,
                chunk_origin.z
            )
        );
    };

    if (!rd || categorized_positions.is_empty()) {
        log_failure(!rd ? "RenderingDevice is null" : "chunk has no categorized blocks");
        return false;
    }

    MeshProcessTimer gpu_slot_wait_timer("[ChunkGpuComputeHelper] GPU mesh slot wait");
    std::lock_guard<std::mutex> gpu_mesh_lock(get_gpu_mesh_build_mutex());
    gpu_slot_wait_timer.finish();
    if (!is_gpu_mesh_build_enabled()) {
        return false;
    }

    MeshProcessTimer conversion_timer("[ChunkGpuComputeHelper] block conversion and validation");
    std::unordered_map<std::string, std::vector<Vector3>> native_categorized =
        ChunkCategorizedConverter::to_native(categorized_positions);
    if (native_categorized.empty()) {
        log_failure("native block conversion produced no blocks");
        return false;
    }

    String unsupported_reason;
    if (ChunkCategorizedConverter::has_unsupported_blocks(
            categorized_positions,
            native_categorized,
            chunk_origin,
            world_stair_blocks,
            stair_mutex,
            unsupported_reason
        )) {
        log_failure(unsupported_reason);
        return false;
    }
    conversion_timer.finish();

    MeshProcessTimer occupancy_timer("[ChunkGpuComputeHelper] flattening and occupancy hash");
    FlatChunkBlockBuffer flat = FlatChunkBlockBuffer::build_from_categorized<Vector3iHash>(
        native_categorized,
        nullptr
    );
    if (flat.total_blocks == 0) {
        log_failure("flattened block buffer is empty");
        return false;
    }

    PackedByteArray occupancy_hash;
    uint32_t occupancy_capacity = 0;
    if (!ChunkOccupancyHashBuilder::build(
            flat, neighbor_opaque_positions, chunk_origin, occupancy_hash, occupancy_capacity)) {
        log_failure("occupancy hash construction failed");
        return false;
    }
    occupancy_timer.finish();

    MeshProcessTimer skylight_timer("[ChunkGpuComputeHelper] skylight preparation");
    const int effective_chunk_size = (chunk_size > 0) ? chunk_size : 16;
    std::vector<Vector3i> extra_opaque_positions =
        ChunkSkylightContextBuilder::collect_extra_opaque_positions(
            categorized_positions,
            chunk_origin,
            world_stair_blocks,
            stair_mutex,
            effective_chunk_size
        );
    extra_opaque_positions.reserve(extra_opaque_positions.size() + neighbor_opaque_positions.size());
    extra_opaque_positions.insert(
        extra_opaque_positions.end(),
        neighbor_opaque_positions.begin(),
        neighbor_opaque_positions.end()
    );

    PackedFloat32Array skylight_values = GpuChunkSkylightBuilder::build_block_skylight_values(
        flat,
        extra_opaque_positions,
        chunk_origin
    );
    skylight_timer.finish();

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<Vector2> uvs;
    std::vector<Color> colors;
    std::vector<int> indices;
    std::vector<unsigned int> type_ids;
    std::vector<unsigned int> face_indices;

    MeshProcessTimer face_cull_timer("[ChunkGpuComputeHelper] GPU face culling");
    if (!ChunkFaceCullDispatcher::dispatch(
            rd,
            "res://Shaders/chunk_face_cull.glsl",
            flat,
            occupancy_hash,
            occupancy_capacity,
            skylight_values,
            vertices,
            normals,
            uvs,
            colors,
            indices,
            type_ids,
            face_indices)) {
        log_failure("GPU face-culling dispatch failed");
        UtilityFunctions::print(vformat(
            "[ChunkGpuComputeHelper] Disabling GPU mesh generation after face-culling failure at origin=(%d, %d, %d).",
            chunk_origin.x,
            chunk_origin.y,
            chunk_origin.z
        ));
        gpu_mesh_build_enabled.store(false);
        UtilityFunctions::push_warning(
            vformat(
                "[ChunkGpuComputeHelper] ChunkFaceCullDispatcher::dispatch failed at origin=(%d, %d, %d), blocks=%d, hash_cap=%d",
                chunk_origin.x,
                chunk_origin.y,
                chunk_origin.z,
                static_cast<uint64_t>(flat.total_blocks),
                static_cast<uint64_t>(occupancy_capacity)
            )
        );
        return false;
    }
    face_cull_timer.finish();

    MeshProcessTimer assembly_timer("[ChunkGpuComputeHelper] surface and collision assembly");

    const bool assembled = GpuChunkSurfaceAssembler::assemble_chunk_data(
        categorized_positions,
        flat,
        vertices,
        normals,
        uvs,
        colors,
        indices,
        type_ids,
        face_indices,
        out_result,
        nullptr,
        chunk_origin,
        chunk_size,
        static_cast<uint8_t>(loaded_neighbor_mask & 0xFFu),
        include_collision
    );
    if (!assembled) {
        log_failure("GPU surface assembly failed");
        UtilityFunctions::print(vformat(
            "[ChunkGpuComputeHelper] Disabling GPU mesh generation after surface-assembly failure at origin=(%d, %d, %d).",
            chunk_origin.x,
            chunk_origin.y,
            chunk_origin.z
        ));
        gpu_mesh_build_enabled.store(false);
        UtilityFunctions::push_warning(
            vformat(
                "[ChunkGpuComputeHelper] GpuChunkSurfaceAssembler::assemble_chunk_data failed at origin=(%d, %d, %d), vertices=%d, indices=%d",
                chunk_origin.x,
                chunk_origin.y,
                chunk_origin.z,
                static_cast<int64_t>(vertices.size()),
                static_cast<int64_t>(indices.size())
            )
        );
        return false;
    }
    assembly_timer.finish();

    return true;
}