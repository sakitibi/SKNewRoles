#include "chunk_face_cull_mesh_unpacker.h"

using namespace godot;

bool ChunkFaceCullMeshUnpacker::unpack(
    const PackedByteArray &vertex_bytes,
    const PackedByteArray &index_bytes,
    uint32_t vertex_count,
    uint32_t index_count,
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

    if (vertex_count == 0u || index_count == 0u) {
        return true;
    }

    const uint32_t required_v_bytes = vertex_count * 16u * static_cast<uint32_t>(sizeof(float));
    const uint32_t required_i_bytes = index_count * static_cast<uint32_t>(sizeof(uint32_t));

    if (vertex_bytes.size() < static_cast<int>(required_v_bytes) ||
        index_bytes.size() < static_cast<int>(required_i_bytes)) {
        return false;
    }

    const float *v_ptr = reinterpret_cast<const float *>(vertex_bytes.ptr());
    const uint32_t *i_ptr = reinterpret_cast<const uint32_t *>(index_bytes.ptr());

    out_vertices.reserve(vertex_count);
    out_normals.reserve(vertex_count);
    out_uvs.reserve(vertex_count);
    out_colors.reserve(vertex_count);
    out_indices.reserve(index_count);
    out_type_ids.reserve(vertex_count);
    out_face_indices.reserve(vertex_count);

    for (uint32_t v = 0; v < vertex_count; ++v) {
        const uint32_t base = v * 16u;
        out_vertices.emplace_back(v_ptr[base + 0u], v_ptr[base + 1u], v_ptr[base + 2u]);
        out_normals.emplace_back(v_ptr[base + 4u], v_ptr[base + 5u], v_ptr[base + 6u]);
        out_uvs.emplace_back(v_ptr[base + 8u], v_ptr[base + 9u]);
        out_type_ids.push_back(static_cast<uint32_t>(v_ptr[base + 10u]));
        out_face_indices.push_back(static_cast<uint32_t>(v_ptr[base + 11u]));
        out_colors.emplace_back(
            v_ptr[base + 12u],
            v_ptr[base + 13u],
            v_ptr[base + 14u],
            v_ptr[base + 15u]
        );
    }

    for (uint32_t k = 0; k < index_count; ++k) {
        out_indices.push_back(static_cast<int32_t>(i_ptr[k]));
    }

    return true;
}