#include "chunk_face_cull_dispatcher.h"
#include "chunk_face_cull_buffer_set.h"
#include "chunk_face_cull_compute_runner.h"
#include "chunk_face_cull_mesh_unpacker.h"
#include "chunk_face_cull_shader_loader.h"
#include "../../../mesh/mesh_process_timer.h"

#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <unordered_map>

using namespace godot;

namespace {
    struct DeviceCullResources {
        ChunkFaceCullBufferSet *buffers = nullptr;
        RID shader = RID();
        RID pipeline = RID();
    };

    std::unordered_map<RenderingDevice *, DeviceCullResources> &get_device_cache() {
        static std::unordered_map<RenderingDevice *, DeviceCullResources> cache;
        return cache;
    }

    void destroy_device_resources(RenderingDevice *rd, DeviceCullResources &res) {
        if (rd != nullptr) {
            if (res.pipeline.is_valid()) {
                rd->free_rid(res.pipeline);
            }
            if (res.buffers != nullptr) {
                if (res.buffers->is_valid()) {
                    res.buffers->destroy(rd);
                }
            }
            if (res.shader.is_valid()) {
                rd->free_rid(res.shader);
            }
        }
        if (res.buffers != nullptr) {
            memdelete(res.buffers);
            res.buffers = nullptr;
        }
        res.pipeline = RID();
        res.shader = RID();
    }

    bool ensure_pipeline_and_buffers(
        RenderingDevice *rd,
        const String &shader_res_path,
        const FlatChunkBlockBuffer &flat,
        const PackedByteArray &occupancy_hash,
        const PackedFloat32Array &skylight_values,
        const ChunkFaceCullBufferSet::Limits &limits,
        DeviceCullResources &out_res
    ) {
        if (!out_res.shader.is_valid() || !out_res.pipeline.is_valid()) {
            destroy_device_resources(rd, out_res);

            Ref<RDShaderSPIRV> spirv = ChunkFaceCullShaderLoader::load_spirv(rd, shader_res_path);
            if (spirv.is_null()) {
                UtilityFunctions::push_warning(
                    vformat("[ChunkFaceCullDispatcher] Failed to load SPIR-V: %s", shader_res_path)
                );
                return false;
            }

            out_res.shader = rd->shader_create_from_spirv(spirv);
            if (!out_res.shader.is_valid()) {
                UtilityFunctions::push_warning(
                    vformat("[ChunkFaceCullDispatcher] Failed to create shader from SPIR-V: %s", shader_res_path)
                );
                destroy_device_resources(rd, out_res);
                return false;
            }

            out_res.pipeline = rd->compute_pipeline_create(out_res.shader);
            if (!out_res.pipeline.is_valid()) {
                UtilityFunctions::push_warning(
                    "[ChunkFaceCullDispatcher] Failed to create compute pipeline."
                );
                destroy_device_resources(rd, out_res);
                return false;
            }
        }

        if (out_res.buffers == nullptr) {
            out_res.buffers = memnew(ChunkFaceCullBufferSet);
        }

        const bool buffers_ok = out_res.buffers->build(
            rd,
            out_res.shader,
            flat,
            occupancy_hash,
            skylight_values,
            limits
        );
        if (!buffers_ok) {
            UtilityFunctions::push_warning(
                "[ChunkFaceCullDispatcher] Failed to build GPU buffers."
            );
            destroy_device_resources(rd, out_res);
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

    DeviceCullResources &res = get_device_cache()[rd];
    if (!ensure_pipeline_and_buffers(rd, shader_res_path, flat, occupancy_hash, skylight_values, limits, res)) {
        return false;
    }

    ChunkFaceCullComputeRunner::ReadbackResult readback;
    const uint32_t type_flags_count = static_cast<uint32_t>(flat.type_flags.size());
    const uint32_t skylight_count = static_cast<uint32_t>(skylight_values.size());

    const bool run_ok = ChunkFaceCullComputeRunner::run_and_readback(
        rd,
        shader_res_path,
        *res.buffers,
        limits,
        flat.total_blocks,
        type_flags_count,
        skylight_count,
        occupancy_capacity,
        readback,
        res.pipeline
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

void ChunkFaceCullDispatcher::cleanup_device(RenderingDevice *rd) {
    if (rd == nullptr) {
        return;
    }
    auto &cache = get_device_cache();
    auto it = cache.find(rd);
    if (it != cache.end()) {
        destroy_device_resources(rd, it->second);
        cache.erase(it);
    }
}

void ChunkFaceCullDispatcher::cleanup() {
    RenderingServer *rs = RenderingServer::get_singleton();
    RenderingDevice *rd = (rs != nullptr) ? rs->get_rendering_device() : nullptr;
    if (rd != nullptr) {
        cleanup_device(rd);
    }
}