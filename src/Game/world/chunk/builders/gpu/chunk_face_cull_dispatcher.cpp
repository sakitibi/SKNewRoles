#include "chunk_face_cull_dispatcher.h"
#include "chunk_gpu_buffer_packer.h"

#include <godot_cpp/classes/rd_shader_file.hpp>
#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/classes/rd_uniform.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

#include <algorithm>
#include <cstring>

using namespace godot;

bool ChunkFaceCullDispatcher::dispatch(
    RenderingDevice *rd,
    const String &shader_res_path,
    const FlatChunkBlockBuffer &flat,
    std::vector<Vector3> &out_vertices,
    std::vector<Vector3> &out_normals,
    std::vector<Vector2> &out_uvs,
    std::vector<int32_t> &out_indices
) {
    if (!rd || flat.total_blocks == 0) {
        return false;
    }

    Ref<Resource> loaded = ResourceLoader::get_singleton()->load(shader_res_path);
    if (loaded.is_null()) {
        return false;
    }

    RDShaderFile *raw_shader_file = Object::cast_to<RDShaderFile>(loaded.ptr());
    Ref<RDShaderFile> shader_file(raw_shader_file);
    if (shader_file.is_null()) {
        return false;
    }

    Ref<RDShaderSPIRV> spirv = shader_file->get_spirv();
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
    b3_bytes.resize(static_cast<int>(max_vertices * 12u * sizeof(float)));
    b3_bytes.fill(0);

    PackedByteArray b4_bytes;
    b4_bytes.resize(static_cast<int>(max_indices * sizeof(uint32_t)));
    b4_bytes.fill(0);

    RID buf_coords = rd->storage_buffer_create(static_cast<uint32_t>(b0_bytes.size()), b0_bytes);
    RID buf_flags = rd->storage_buffer_create(static_cast<uint32_t>(b1_bytes.size()), b1_bytes);
    RID buf_counters = rd->storage_buffer_create(static_cast<uint32_t>(b2_bytes.size()), b2_bytes);
    RID buf_vertices = rd->storage_buffer_create(static_cast<uint32_t>(b3_bytes.size()), b3_bytes);
    RID buf_indices = rd->storage_buffer_create(static_cast<uint32_t>(b4_bytes.size()), b4_bytes);

    GpuRidGuard g_coords(rd, buf_coords);
    GpuRidGuard g_flags(rd, buf_flags);
    GpuRidGuard g_counters(rd, buf_counters);
    GpuRidGuard g_vertices(rd, buf_vertices);
    GpuRidGuard g_indices(rd, buf_indices);

    if (!buf_coords.is_valid() || !buf_flags.is_valid() || !buf_counters.is_valid() ||
        !buf_vertices.is_valid() || !buf_indices.is_valid()) {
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

    RID uniform_set = rd->uniform_set_create(uniforms, shader, 0);
    GpuRidGuard uniform_guard(rd, uniform_set);
    if (!uniform_set.is_valid()) {
        return false;
    }

    struct PushConstants {
        uint32_t total_blocks;
        uint32_t pad0;
        uint32_t pad1;
        uint32_t pad2;
    } push{flat.total_blocks, 0u, 0u, 0u};

    PackedByteArray push_bytes;
    push_bytes.resize(sizeof(PushConstants));
    std::memcpy(push_bytes.ptrw(), &push, sizeof(PushConstants));

    const uint32_t groups_x = (flat.total_blocks + 63u) / 64u;
    int64_t compute_list = rd->compute_list_begin();
    rd->compute_list_bind_compute_pipeline(compute_list, pipeline);
    rd->compute_list_bind_uniform_set(compute_list, uniform_set, 0);
    rd->compute_list_set_push_constant(compute_list, push_bytes, static_cast<uint32_t>(push_bytes.size()));
    rd->compute_list_dispatch(compute_list, groups_x, 1u, 1u);
    rd->compute_list_end();

    rd->submit();
    rd->sync();

    PackedByteArray out_counter_bytes = rd->buffer_get_data(buf_counters);
    uint32_t out_counts[2] = {0u, 0u};
    if (out_counter_bytes.size() >= static_cast<int>(sizeof(out_counts))) {
        std::memcpy(out_counts, out_counter_bytes.ptr(), sizeof(out_counts));
    }

    const uint32_t v_count = std::min(out_counts[0], max_vertices);
    const uint32_t i_count = std::min(out_counts[1], max_indices);

    PackedByteArray out_v_bytes = rd->buffer_get_data(buf_vertices, 0, v_count * 12u * sizeof(float));
    PackedByteArray out_i_bytes = rd->buffer_get_data(buf_indices, 0, i_count * sizeof(uint32_t));

    if (out_v_bytes.size() < static_cast<int>(v_count * 12u * sizeof(float)) ||
        out_i_bytes.size() < static_cast<int>(i_count * sizeof(uint32_t))) {
        return false;
    }

    const float *v_ptr = reinterpret_cast<const float *>(out_v_bytes.ptr());
    const uint32_t *i_ptr = reinterpret_cast<const uint32_t *>(out_i_bytes.ptr());

    out_vertices.clear();
    out_normals.clear();
    out_uvs.clear();
    out_indices.clear();

    out_vertices.reserve(v_count);
    out_normals.reserve(v_count);
    out_uvs.reserve(v_count);
    out_indices.reserve(i_count);

    for (uint32_t v = 0; v < v_count; ++v) {
        const uint32_t base = v * 12u;
        out_vertices.emplace_back(v_ptr[base + 0u], v_ptr[base + 1u], v_ptr[base + 2u]);
        out_normals.emplace_back(v_ptr[base + 4u], v_ptr[base + 5u], v_ptr[base + 6u]);
        out_uvs.emplace_back(v_ptr[base + 8u], v_ptr[base + 9u]);
    }

    for (uint32_t k = 0; k < i_count; ++k) {
        out_indices.push_back(static_cast<int32_t>(i_ptr[k]));
    }

    return true;
}