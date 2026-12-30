#include "chunk_face_cull_dispatcher.h"
#include "chunk_face_cull_buffer_set.h"
#include "chunk_face_cull_compute_runner.h"
#include "chunk_face_cull_mesh_unpacker.h"
#include "chunk_face_cull_shader_loader.h"
#include "../../../mesh/mesh_process_timer.h"

#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

bool ChunkFaceCullDispatcher::dispatch(
    RenderingDevice *rd,
    const String &shader_res_path,
    const FlatChunkBlockBuffer &flat,
    const PackedByteArray &occupancy_hash,
    unsigned int occupancy_capacity,
    const PackedFloat32Array &skylight_values,
    std::vector<Vector3> &out_vertices,
    std::vector<Vector3> &out_normals,
    std::vector<Vector2> &out_uvs,
    std::vector<Color> &out_colors,
    std::vector<int> &out_indices,
    std::vector<unsigned int> &out_type_ids,
    std::vector<unsigned int> &out_face_indices
) {
    out_vertices.clear();
    out_normals.clear();
    out_uvs.clear();
    out_colors.clear();
    out_indices.clear();
    out_type_ids.clear();
    out_face_indices.clear();

    if (!rd || flat.total_blocks == 0 || occupancy_capacity == 0 ||
        (occupancy_capacity & (occupancy_capacity - 1u)) != 0u ||
        occupancy_hash.is_empty()) {
        UtilityFunctions::push_warning(
            "[ChunkFaceCullDispatcher] Invalid dispatch arguments or occupancy hash."
        );
        return false;
    }

    ChunkFaceCullBufferSet::Limits limits;
    if (!ChunkFaceCullBufferSet::compute_limits(flat.total_blocks, limits)) {
        return false;
    }

    MeshProcessTimer resource_timer("[ChunkFaceCullDispatcher] shader and storage buffer setup");
    Ref<RDShaderSPIRV> spirv = ChunkFaceCullShaderLoader::load_spirv(rd, shader_res_path);
    if (spirv.is_null()) {
        UtilityFunctions::push_warning(
            vformat("[ChunkFaceCullDispatcher] Failed to load SPIR-V: %s", shader_res_path)
        );
        return false;
    }

    RID shader = rd->shader_create_from_spirv(spirv);
    if (!shader.is_valid()) {
        UtilityFunctions::push_warning(
            vformat("[ChunkFaceCullDispatcher] Failed to create shader from SPIR-V: %s", shader_res_path)
        );
        return false;
    }

    ChunkFaceCullBufferSet buffers;
    const bool buffers_ok = buffers.build(rd, shader, flat, occupancy_hash, skylight_values, limits);
    if (!buffers_ok) {
        rd->free_rid(shader);
        return false;
    }
    resource_timer.finish();

    ChunkFaceCullComputeRunner::ReadbackResult readback;
    const uint32_t type_flags_count = static_cast<uint32_t>(flat.type_flags.size());
    const uint32_t skylight_count = static_cast<uint32_t>(skylight_values.size());

    const bool run_ok = ChunkFaceCullComputeRunner::run_and_readback(
        rd,
        shader_res_path,
        buffers,
        limits,
        flat.total_blocks,
        type_flags_count,
        skylight_count,
        occupancy_capacity,
        readback
    );

    buffers.destroy(rd);
    rd->free_rid(shader);

    if (!run_ok) {
        return false;
    }

    if (readback.vertex_count == 0u || readback.index_count == 0u) {
        return true;
    }

    MeshProcessTimer unpack_timer("[ChunkFaceCullDispatcher] GPU mesh unpacking");
    return ChunkFaceCullMeshUnpacker::unpack(
        readback.vertex_bytes,
        readback.index_bytes,
        readback.vertex_count,
        readback.index_count,
        out_vertices,
        out_normals,
        out_uvs,
        out_colors,
        out_indices,
        out_type_ids,
        out_face_indices
    );
}