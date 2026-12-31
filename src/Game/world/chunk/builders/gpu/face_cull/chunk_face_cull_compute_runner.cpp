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
        uint32_t total_blocks;
        uint32_t type_flags_count;
        uint32_t skylight_count;
        uint32_t pad2;
        uint32_t occupancy_capacity;
        uint32_t pad3;
        uint32_t pad4;
        uint32_t pad5;
    };

    void free_if_valid(RenderingDevice *rd, RID &rid) {
        if (rd != nullptr && rid.is_valid()) {
            rd->free_rid(rid);
        }
        rid = RID();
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
    ReadbackResult &out_result,
    const RID &cached_pipeline
) {
    out_result = ReadbackResult{};

    if (rd == nullptr || !buffers.is_valid() || total_blocks == 0u) {
        return false;
    }

    RID shader = RID();
    RID pipeline = cached_pipeline;
    const bool owns_pipeline = !pipeline.is_valid();

    if (owns_pipeline) {
        MeshProcessTimer pipeline_timer("[ChunkFaceCullComputeRunner] shader and pipeline setup");
        Ref<RDShaderSPIRV> spirv = ChunkFaceCullShaderLoader::load_spirv(rd, shader_res_path);
        if (spirv.is_null()) {
            UtilityFunctions::push_warning(
                vformat("[ChunkFaceCullComputeRunner] Failed to load SPIR-V: %s", shader_res_path)
            );
            return false;
        }

        shader = rd->shader_create_from_spirv(spirv);
        if (!shader.is_valid()) {
            UtilityFunctions::push_warning(
                vformat("[ChunkFaceCullComputeRunner] Failed to create shader from SPIR-V: %s", shader_res_path)
            );
            return false;
        }

        pipeline = rd->compute_pipeline_create(shader);
        if (!pipeline.is_valid()) {
            UtilityFunctions::push_warning(
                "[ChunkFaceCullComputeRunner] Failed to create compute pipeline."
            );
            free_if_valid(rd, shader);
            return false;
        }
        pipeline_timer.finish();
    }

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
    push_bytes.resize(static_cast<int32_t>(sizeof(PushConstants)));
    std::memcpy(push_bytes.ptrw(), &push, sizeof(PushConstants));

    const uint32_t groups_x = (total_blocks + 63u) / 64u;
    MeshProcessTimer dispatch_timer("[ChunkFaceCullComputeRunner] dispatch and submit");
    int64_t compute_list = rd->compute_list_begin();
    rd->compute_list_bind_compute_pipeline(compute_list, pipeline);
    rd->compute_list_bind_uniform_set(compute_list, buffers.uniform_set, 0);
    rd->compute_list_set_push_constant(compute_list, push_bytes, static_cast<uint32_t>(push_bytes.size()));
    rd->compute_list_dispatch(compute_list, groups_x, 1u, 1u);
    rd->compute_list_end();

    rd->submit();
    dispatch_timer.finish();

    MeshProcessTimer sync_timer("[ChunkFaceCullComputeRunner] GPU sync");
    rd->sync();
    sync_timer.finish();

    MeshProcessTimer readback_timer("[ChunkFaceCullComputeRunner] GPU buffer readback");
    PackedByteArray out_counter_bytes = rd->buffer_get_data(buffers.buf_counters);
    uint32_t out_counts[2] = {0u, 0u};
    if (out_counter_bytes.size() >= static_cast<int32_t>(sizeof(out_counts))) {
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
        const uint32_t v_bytes_len = v_count * 16u * static_cast<uint32_t>(sizeof(float));
        const uint32_t i_bytes_len = i_count * static_cast<uint32_t>(sizeof(uint32_t));
        out_result.vertex_bytes = rd->buffer_get_data(buffers.buf_vertices, 0, v_bytes_len);
        out_result.index_bytes = rd->buffer_get_data(buffers.buf_indices, 0, i_bytes_len);
    }
    readback_timer.finish();

    if (owns_pipeline) {
        free_if_valid(rd, pipeline);
        free_if_valid(rd, shader);
    }
    return true;
}