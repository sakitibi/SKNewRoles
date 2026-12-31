#include "chunk_face_cull_buffer_set.h"
#include "../chunk_gpu_buffer_packer.h"

#include <godot_cpp/classes/rd_uniform.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <limits>

using namespace godot;

namespace {
    Ref<RDUniform> make_storage_uniform(int binding, const RID &rid) {
        Ref<RDUniform> u;
        u.instantiate();
        u->set_uniform_type(RenderingDevice::UNIFORM_TYPE_STORAGE_BUFFER);
        u->set_binding(binding);
        u->add_id(rid);
        return u;
    }

    void free_if_valid(RenderingDevice *rd, RID &rid) {
        if (rd && rid.is_valid()) {
            rd->free_rid(rid);
            rid = RID();
        }
    }
}

bool ChunkFaceCullBufferSet::compute_limits(uint32_t total_blocks, Limits &out_limits) {
    if (total_blocks == 0u) {
        return false;
    }

    const uint64_t total_blocks_64 = static_cast<uint64_t>(total_blocks);
    const uint64_t max_faces_64 = total_blocks_64 * 6u;
    const uint64_t max_vertices_64 = max_faces_64 * 4u;
    const uint64_t max_indices_64 = max_faces_64 * 6u;
    const uint64_t v_buf_bytes_64 = max_vertices_64 * 16u * sizeof(float);
    const uint64_t i_buf_bytes_64 = max_indices_64 * sizeof(unsigned int);

    if (max_vertices_64 > static_cast<uint64_t>(std::numeric_limits<uint32_t>::max()) ||
        max_indices_64 > static_cast<uint64_t>(std::numeric_limits<uint32_t>::max()) ||
        v_buf_bytes_64 > static_cast<uint64_t>(std::numeric_limits<int>::max()) ||
        i_buf_bytes_64 > static_cast<uint64_t>(std::numeric_limits<int>::max())) {
        UtilityFunctions::push_warning(
            vformat(
                "[ChunkFaceCullBufferSet] Buffer size exceeds safe limits for total_blocks=%d.",
                static_cast<int64_t>(total_blocks)
            )
        );
        return false;
    }

    out_limits.max_vertices = static_cast<uint32_t>(max_vertices_64);
    out_limits.max_indices = static_cast<uint32_t>(max_indices_64);
    out_limits.v_buf_bytes = v_buf_bytes_64;
    out_limits.i_buf_bytes = i_buf_bytes_64;
    return true;
}

bool ChunkFaceCullBufferSet::build(
    RenderingDevice *rd,
    const RID &shader,
    const FlatChunkBlockBuffer &flat,
    const PackedByteArray &occupancy_hash,
    const PackedFloat32Array &skylight_values,
    const Limits &limits
) {
    destroy(rd);
    if (!rd || !shader.is_valid() || occupancy_hash.is_empty()) {
        return false;
    }

    PackedByteArray b0_bytes = ChunkGpuBufferPacker::pack_ivec4_blocks(flat);
    PackedByteArray b1_bytes = ChunkGpuBufferPacker::pack_uint32_array(flat.type_flags);

    if (b0_bytes.is_empty() || b1_bytes.is_empty()) {
        UtilityFunctions::push_warning(
            "[ChunkFaceCullBufferSet] Packed block coords or type_flags buffer is empty."
        );
        return false;
    }

    PackedByteArray b2_bytes;
    b2_bytes.resize(static_cast<int>(2 * sizeof(uint32_t)));
    b2_bytes.fill(0);

    PackedByteArray b3_bytes;
    b3_bytes.resize(static_cast<int>(limits.v_buf_bytes));
    b3_bytes.fill(0);

    PackedByteArray b4_bytes;
    b4_bytes.resize(static_cast<int>(limits.i_buf_bytes));
    b4_bytes.fill(0);

    PackedFloat32Array sky_arr;
    sky_arr.resize(static_cast<int>(flat.total_blocks));
    float *sky_ptr = sky_arr.ptrw();
    for (unsigned int i = 0; i < flat.total_blocks; ++i) {
        sky_ptr[i] = (static_cast<int>(i) < skylight_values.size()) ? skylight_values[static_cast<int>(i)] : 1.0f;
    }
    PackedByteArray b6_bytes = sky_arr.to_byte_array();
    if (b6_bytes.is_empty()) {
        UtilityFunctions::push_warning(
            "[ChunkFaceCullBufferSet] Skylight byte buffer is empty."
        );
        return false;
    }

    if (!buf_coords.is_valid()) {
        buf_coords = rd->storage_buffer_create(static_cast<unsigned int>(b0_bytes.size()), b0_bytes);
    }
    if (!buf_flags.is_valid()) {
        buf_flags = rd->storage_buffer_create(static_cast<unsigned int>(b1_bytes.size()), b1_bytes);
    }
    if (!buf_counters.is_valid()) {
        buf_counters = rd->storage_buffer_create(static_cast<unsigned int>(b2_bytes.size()), b2_bytes);
    }
    if (!buf_vertices.is_valid()) {
        buf_vertices = rd->storage_buffer_create(static_cast<unsigned int>(b3_bytes.size()), b3_bytes);
    }
    if (!buf_indices.is_valid()) {
        buf_indices = rd->storage_buffer_create(static_cast<unsigned int>(b4_bytes.size()), b4_bytes);
    }
    if (!buf_occupancy.is_valid()) {
        buf_occupancy = rd->storage_buffer_create(static_cast<unsigned int>(occupancy_hash.size()), occupancy_hash);
    }
    if (!buf_skylight.is_valid()) {
        buf_skylight = rd->storage_buffer_create(static_cast<unsigned int>(b6_bytes.size()), b6_bytes);
    }

    if (!buf_coords.is_valid() || !buf_flags.is_valid() || !buf_counters.is_valid() ||
        !buf_vertices.is_valid() || !buf_indices.is_valid() || !buf_occupancy.is_valid() ||
        !buf_skylight.is_valid()) {
        UtilityFunctions::push_warning(
            "[ChunkFaceCullBufferSet] Failed to create one or more storage buffers."
        );
        destroy(rd);
        return false;
    }

    TypedArray<RDUniform> uniforms;
    uniforms.push_back(make_storage_uniform(0, buf_coords));
    uniforms.push_back(make_storage_uniform(1, buf_flags));
    uniforms.push_back(make_storage_uniform(2, buf_counters));
    uniforms.push_back(make_storage_uniform(3, buf_vertices));
    uniforms.push_back(make_storage_uniform(4, buf_indices));
    uniforms.push_back(make_storage_uniform(5, buf_occupancy));
    uniforms.push_back(make_storage_uniform(6, buf_skylight));

    uniform_set = rd->uniform_set_create(uniforms, shader, 0);
    if (!uniform_set.is_valid()) {
        UtilityFunctions::push_warning(
            "[ChunkFaceCullBufferSet] Failed to create uniform set."
        );
        destroy(rd);
        return false;
    }

    return true;
}

void ChunkFaceCullBufferSet::destroy(RenderingDevice *rd) {
    if (!rd) {
        uniform_set = RID();
        buf_skylight = RID();
        buf_occupancy = RID();
        buf_indices = RID();
        buf_vertices = RID();
        buf_counters = RID();
        buf_flags = RID();
        buf_coords = RID();
        return;
    }

    free_if_valid(rd, uniform_set);
    free_if_valid(rd, buf_skylight);
    free_if_valid(rd, buf_occupancy);
    free_if_valid(rd, buf_indices);
    free_if_valid(rd, buf_vertices);
    free_if_valid(rd, buf_counters);
    free_if_valid(rd, buf_flags);
    free_if_valid(rd, buf_coords);
}