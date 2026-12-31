#include "chunk_face_cull_dispatcher.h"
#include "chunk_face_cull_buffer_set.h"
#include "chunk_face_cull_compute_runner.h"
#include "chunk_face_cull_mesh_unpacker.h"
#include "chunk_face_cull_shader_loader.h"
#include "../../../mesh/mesh_process_timer.h"

#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

namespace {
    ChunkFaceCullBufferSet *g_buffers = nullptr;
    RID g_shader = RID();
    RID g_pipeline = RID();

    void destroy_all_resources(RenderingDevice *rd) {
        if (rd != nullptr) {
            if (g_pipeline.is_valid()) {
                rd->free_rid(g_pipeline);
            }
            if (g_buffers != nullptr) {
                if (g_buffers->is_valid()) {
                    g_buffers->destroy(rd);
                }
            }
            if (g_shader.is_valid()) {
                rd->free_rid(g_shader);
            }
        }
        if (g_buffers != nullptr) {
            memdelete(g_buffers);
            g_buffers = nullptr;
        }
        g_pipeline = RID();
        g_shader = RID();
    }

    bool init_resources(
        RenderingDevice *rd,
        const String &shader_res_path,
        const FlatChunkBlockBuffer &flat,
        const PackedByteArray &occupancy_hash,
        const PackedFloat32Array &skylight_values,
        const ChunkFaceCullBufferSet::Limits &limits
    ) {
        destroy_all_resources(rd);

        Ref<RDShaderSPIRV> spirv = ChunkFaceCullShaderLoader::load_spirv(rd, shader_res_path);
        if (spirv.is_null()) {
            UtilityFunctions::push_warning(
                vformat("[ChunkFaceCullDispatcher] Failed to load SPIR-V: %s", shader_res_path)
            );
            return false;
        }

        g_shader = rd->shader_create_from_spirv(spirv);
        if (!g_shader.is_valid()) {
            UtilityFunctions::push_warning(
                vformat("[ChunkFaceCullDispatcher] Failed to create shader from SPIR-V: %s", shader_res_path)
            );
            destroy_all_resources(rd);
            return false;
        }

        g_buffers = memnew(ChunkFaceCullBufferSet);
        const bool buffers_ok = g_buffers->build(rd, g_shader, flat, occupancy_hash, skylight_values, limits);
        if (!buffers_ok) {
            UtilityFunctions::push_warning(
                "[ChunkFaceCullDispatcher] Failed to build GPU buffers."
            );
            destroy_all_resources(rd);
            return false;
        }

        g_pipeline = rd->compute_pipeline_create(g_shader);
        if (!g_pipeline.is_valid()) {
            UtilityFunctions::push_warning(
                "[ChunkFaceCullDispatcher] Failed to create compute pipeline."
            );
            destroy_all_resources(rd);
            return false;
        }

        return true;
    }
}

bool ChunkFaceCullDispatcher::dispatch(
    RenderingDevice *rd,
    const String &shader_res_path,
    const FlatChunkBlockBuffer &flat,
    const PackedByteArray &occupancy_hash,
    uint32_t occupancy_capacity,
    const PackedFloat32Array &skylight_values,
    std::vector<Vector3> &out_vertices,
    std::vector<Vector3> &out_normals,
    std::vector<Vector2> &out_uvs,
    std::vector<Color> &out_colors,
    std::vector<int32_t> &out_indices,
    std::vector<uint32_t> &out_type_ids,
    std::vector<uint32_t> &out_face_indices
) {
    out_vertices.clear();
    out_normals.clear();
    out_uvs.clear();
    out_colors.clear();
    out_indices.clear();
    out_type_ids.clear();
    out_face_indices.clear();

    if (rd == nullptr || flat.total_blocks == 0 || occupancy_capacity == 0u ||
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

    if (g_buffers == nullptr || !g_buffers->is_valid() || !g_shader.is_valid() || !g_pipeline.is_valid()) {
        if (!init_resources(rd, shader_res_path, flat, occupancy_hash, skylight_values, limits)) {
            return false;
        }
    }

    ChunkFaceCullComputeRunner::ReadbackResult readback;
    const uint32_t type_flags_count = static_cast<uint32_t>(flat.type_flags.size());
    const uint32_t skylight_count = static_cast<uint32_t>(skylight_values.size());

    const bool run_ok = ChunkFaceCullComputeRunner::run_and_readback(
        rd,
        shader_res_path,
        *g_buffers,
        limits,
        flat.total_blocks,
        type_flags_count,
        skylight_count,
        occupancy_capacity,
        readback
    );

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

void ChunkFaceCullDispatcher::cleanup() {
    RenderingServer *rs = RenderingServer::get_singleton();
    RenderingDevice *rd = (rs != nullptr) ? rs->get_rendering_device() : nullptr;
    if (rd != nullptr) {
        destroy_all_resources(rd);
    }
}