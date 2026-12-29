#include "chunk_face_cull_dispatcher.h"
#include "chunk_face_cull_mesh_unpacker.h"
#include "chunk_face_cull_shader_loader.h"
#include "../chunk_gpu_buffer_packer.h"

#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/classes/rd_uniform.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <algorithm>
#include <cstring>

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
        return false;
    }

    Ref<RDShaderSPIRV> spirv = ChunkFaceCullShaderLoader::load_spirv(rd, shader_res_path);
    if (spirv.is_null()) {
        return false;
    }

    RID shader = rd->shader_create_from_spirv(spirv);
    if (!shader.is_valid()) {
        return false;
    }
    GpuRidGuard shader_guard(rd, shader);

    RID pipeline = rd->compute_pipeline_create(shader);
    if (!pipeline.is_valid()) {
        return false;
    }
    GpuRidGuard pipeline_guard(rd, pipeline);

    const uint32_t max_faces = flat.total_blocks * 6u;
    const uint32_t max_vertices = max_faces * 4u;
    const uint32_t max_indices = max_faces * 6u;

    PackedByteArray b0_bytes = ChunkGpuBufferPacker::pack_ivec4_blocks(flat);
    PackedByteArray b1_bytes = ChunkGpuBufferPacker::pack_uint32_array(flat.type_flags);

    PackedByteArray b2_bytes;
    b2_bytes.resize(static_cast<int>(2 * sizeof(uint32_t)));
    b2_bytes.fill(0);

    PackedByteArray b3_bytes;
    b3_bytes.resize(static_cast<int>(max_vertices * 16u * sizeof(float)));
    b3_bytes.fill(0);

    PackedByteArray b4_bytes;
    b4_bytes.resize(static_cast<int>(max_indices * sizeof(unsigned int)));
    b4_bytes.fill(0);

    PackedFloat32Array sky_arr;
    sky_arr.resize(static_cast<int>(flat.total_blocks));
    float *sky_ptr = sky_arr.ptrw();
    for (unsigned int i = 0; i < flat.total_blocks; ++i) {
        sky_ptr[i] = (static_cast<int>(i) < skylight_values.size()) ? skylight_values[static_cast<int>(i)] : 1.0f;
    }
    PackedByteArray b6_bytes = sky_arr.to_byte_array();

    RID buf_coords = rd->storage_buffer_create(static_cast<unsigned int>(b0_bytes.size()), b0_bytes);
    RID buf_flags = rd->storage_buffer_create(static_cast<unsigned int>(b1_bytes.size()), b1_bytes);
    RID buf_counters = rd->storage_buffer_create(static_cast<unsigned int>(b2_bytes.size()), b2_bytes);
    RID buf_vertices = rd->storage_buffer_create(static_cast<unsigned int>(b3_bytes.size()), b3_bytes);
    RID buf_indices = rd->storage_buffer_create(static_cast<unsigned int>(b4_bytes.size()), b4_bytes);
    RID buf_occupancy = rd->storage_buffer_create(static_cast<unsigned int>(occupancy_hash.size()), occupancy_hash);
    RID buf_skylight = rd->storage_buffer_create(static_cast<unsigned int>(b6_bytes.size()), b6_bytes);

    GpuRidGuard g_coords(rd, buf_coords);
    GpuRidGuard g_flags(rd, buf_flags);
    GpuRidGuard g_counters(rd, buf_counters);
    GpuRidGuard g_vertices(rd, buf_vertices);
    GpuRidGuard g_indices(rd, buf_indices);
    GpuRidGuard g_occupancy(rd, buf_occupancy);
    GpuRidGuard g_skylight(rd, buf_skylight);

    if (!buf_coords.is_valid() || !buf_flags.is_valid() || !buf_counters.is_valid() ||
        !buf_vertices.is_valid() || !buf_indices.is_valid() || !buf_occupancy.is_valid() ||
        !buf_skylight.is_valid()) {
        return false;
    }

    auto make_uniform = [](RenderingDevice::UniformType type, int binding, const RID &rid) {
        Ref<RDUniform> u;
        u.instantiate();
        u->set_uniform_type(type);
        u->set_binding(binding);
        u->add_id(rid);
        return u;
    };

    TypedArray<RDUniform> uniforms;
    uniforms.push_back(make_uniform(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 0, buf_coords));
    uniforms.push_back(make_uniform(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 1, buf_flags));
    uniforms.push_back(make_uniform(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 2, buf_counters));
    uniforms.push_back(make_uniform(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 3, buf_vertices));
    uniforms.push_back(make_uniform(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 4, buf_indices));
    uniforms.push_back(make_uniform(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 5, buf_occupancy));
    uniforms.push_back(make_uniform(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER, 6, buf_skylight));

    RID uniform_set = rd->uniform_set_create(uniforms, shader, 0);
    GpuRidGuard uniform_guard(rd, uniform_set);
    if (!uniform_set.is_valid()) {
        return false;
    }

    struct PushConstants {
        unsigned int total_blocks;
        unsigned int pad0;
        unsigned int pad1;
        unsigned int pad2;
        unsigned int occupancy_capacity;
        unsigned int pad3;
        unsigned int pad4;
        unsigned int pad5;
    } push{flat.total_blocks, 0u, 0u, 0u, occupancy_capacity, 0u, 0u, 0u};

    PackedByteArray push_bytes;
    push_bytes.resize(sizeof(PushConstants));
    std::memcpy(push_bytes.ptrw(), &push, sizeof(PushConstants));

    const unsigned int groups_x = (flat.total_blocks + 63u) / 64u;
    long long compute_list = rd->compute_list_begin();
    rd->compute_list_bind_compute_pipeline(compute_list, pipeline);
    rd->compute_list_bind_uniform_set(compute_list, uniform_set, 0);
    rd->compute_list_set_push_constant(compute_list, push_bytes, static_cast<unsigned int>(push_bytes.size()));
    rd->compute_list_dispatch(compute_list, groups_x, 1u, 1u);
    rd->compute_list_end();

    rd->submit();
    rd->sync();

    PackedByteArray out_counter_bytes = rd->buffer_get_data(buf_counters);
    unsigned int out_counts[2] = {0u, 0u};
    if (out_counter_bytes.size() >= static_cast<int>(sizeof(out_counts))) {
        std::memcpy(out_counts, out_counter_bytes.ptr(), sizeof(out_counts));
    }

    const unsigned int v_count = std::min(out_counts[0], max_vertices);
    const unsigned int i_count = std::min(out_counts[1], max_indices);

    if (v_count == 0u || i_count == 0u) {
        return true;
    }

    const unsigned int v_bytes_len = v_count * 16u * static_cast<unsigned int>(sizeof(float));
    const unsigned int i_bytes_len = i_count * static_cast<unsigned int>(sizeof(unsigned int));

    PackedByteArray out_v_bytes = rd->buffer_get_data(buf_vertices, 0, v_bytes_len);
    PackedByteArray out_i_bytes = rd->buffer_get_data(buf_indices, 0, i_bytes_len);

    return ChunkFaceCullMeshUnpacker::unpack(
        out_v_bytes,
        out_i_bytes,
        v_count,
        i_count,
        out_vertices,
        out_normals,
        out_uvs,
        out_colors,
        out_indices,
        out_type_ids,
        out_face_indices
    );
}