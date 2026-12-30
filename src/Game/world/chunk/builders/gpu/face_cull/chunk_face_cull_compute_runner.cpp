#include "chunk_face_cull_compute_runner.h"
#include "chunk_face_cull_shader_loader.h"
#include "../../../mesh/mesh_process_timer.h"

#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cstring>

using namespace godot;

namespace {
    struct PushConstants {
        unsigned int total_blocks;
        unsigned int type_flags_count;
        unsigned int skylight_count;
        unsigned int pad2;
        unsigned int occupancy_capacity;
        unsigned int pad3;
        unsigned int pad4;
        unsigned int pad5;
    };

    void free_if_valid(RenderingDevice *rd, RID &rid) {
        if (rd && rid.is_valid()) {
            rd->free_rid(rid);
            rid = RID();
        }
    }
}

bool ChunkFaceCullComputeRunner::run_and_readback(
    RenderingDevice *rd,
    const String &shader_res_path,
    const ChunkFaceCullBufferSet &buffers,
    const ChunkFaceCullBufferSet::Limits &limits,
    uint32_t total_blocks,
    uint32_t type_flags_count,
    uint32_t skylight_count,
    uint32_t occupancy_capacity,
    ReadbackResult &out_result
) {
    out_result = ReadbackResult{};

    if (!rd || !buffers.is_valid() || total_blocks == 0u) {
        return false;
    }

    MeshProcessTimer pipeline_timer("[ChunkFaceCullComputeRunner] shader and pipeline setup");
    Ref<RDShaderSPIRV> spirv = ChunkFaceCullShaderLoader::load_spirv(rd, shader_res_path);
    if (spirv.is_null()) {
        UtilityFunctions::push_warning(
            vformat("[ChunkFaceCullComputeRunner] Failed to load SPIR-V: %s", shader_res_path)
        );
        return false;
    }

    RID shader = rd->shader_create_from_spirv(spirv);
    if (!shader.is_valid()) {
        UtilityFunctions::push_warning(
            vformat("[ChunkFaceCullComputeRunner] Failed to create shader from SPIR-V: %s", shader_res_path)
        );
        return false;
    }

    RID pipeline = rd->compute_pipeline_create(shader);
    if (!pipeline.is_valid()) {
        UtilityFunctions::push_warning(
            "[ChunkFaceCullComputeRunner] Failed to create compute pipeline."
        );
        free_if_valid(rd, shader);
        return false;
    }
    pipeline_timer.finish();

    PushConstants push{
        total_blocks,
        type_flags_count,
        skylight_count,
        0u,
        occupancy_capacity,
        0u,
        0u,
        0u
    };
    PackedByteArray push_bytes;
    push_bytes.resize(sizeof(PushConstants));
    std::memcpy(push_bytes.ptrw(), &push, sizeof(PushConstants));

    const unsigned int groups_x = (total_blocks + 63u) / 64u;
    MeshProcessTimer dispatch_timer("[ChunkFaceCullComputeRunner] dispatch and submit");
    long long compute_list = rd->compute_list_begin();
    rd->compute_list_bind_compute_pipeline(compute_list, pipeline);
    rd->compute_list_bind_uniform_set(compute_list, buffers.uniform_set, 0);
    rd->compute_list_set_push_constant(compute_list, push_bytes, static_cast<unsigned int>(push_bytes.size()));
    rd->compute_list_dispatch(compute_list, groups_x, 1u, 1u);
    rd->compute_list_end();

    rd->submit();
    dispatch_timer.finish();

    MeshProcessTimer sync_timer("[ChunkFaceCullComputeRunner] GPU sync");
    rd->sync();
    sync_timer.finish();

    MeshProcessTimer readback_timer("[ChunkFaceCullComputeRunner] GPU buffer readback");
    PackedByteArray out_counter_bytes = rd->buffer_get_data(buffers.buf_counters);
    unsigned int out_counts[2] = {0u, 0u};
    if (out_counter_bytes.size() >= static_cast<int>(sizeof(out_counts))) {
        std::memcpy(out_counts, out_counter_bytes.ptr(), sizeof(out_counts));
    }

    if (out_counts[0] > limits.max_vertices || out_counts[1] > limits.max_indices) {
        UtilityFunctions::push_warning(
            vformat(
                "[ChunkFaceCullComputeRunner] Output counter exceeded capacity: v=%d/%d, i=%d/%d",
                static_cast<int64_t>(out_counts[0]),
                static_cast<int64_t>(limits.max_vertices),
                static_cast<int64_t>(out_counts[1]),
                static_cast<int64_t>(limits.max_indices)
            )
        );
    }

    const uint32_t v_count = std::min(out_counts[0], limits.max_vertices);
    const uint32_t i_count = std::min(out_counts[1], limits.max_indices);

    out_result.vertex_count = v_count;
    out_result.index_count = i_count;

    if (v_count > 0u && i_count > 0u) {
        const unsigned int v_bytes_len = v_count * 16u * static_cast<unsigned int>(sizeof(float));
        const unsigned int i_bytes_len = i_count * static_cast<unsigned int>(sizeof(unsigned int));
        out_result.vertex_bytes = rd->buffer_get_data(buffers.buf_vertices, 0, v_bytes_len);
        out_result.index_bytes = rd->buffer_get_data(buffers.buf_indices, 0, i_bytes_len);
    }
    readback_timer.finish();

    free_if_valid(rd, pipeline);
    free_if_valid(rd, shader);
    return true;
}