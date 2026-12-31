#include "chunk_mesh_gpu_builder.h"
#include "face_cull/chunk_face_cull_dispatcher.h"
#include "chunk_occupancy_hash_builder.h"
#include "skylight/chunk_skylight_context_builder.h"
#include "flat_chunk_buffer.h"
#include "skylight/gpu_chunk_skylight_builder.h"
#include "gpu_chunk_surface_assembler.h"
#include "processing/native_block_classifier.h"

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

bool ChunkMeshGpuBuilder::is_compute_available() {
    RenderingServer *rs = RenderingServer::get_singleton();
    if (!rs) {
        return false;
    }

    RenderingDevice *rd = rs->create_local_rendering_device();
    if (!rd) {
        return false;
    }

    memdelete(rd);
    return true;
}

template <typename ExtraHashT>
bool ChunkMeshGpuBuilder::try_build(
    RenderingDevice *rd,
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask,
    PureChunkData &out_result
) {
    if (!rd || native_categorized.empty()) {
        return false;
    }

    if (extra_stair_blocks != nullptr && !extra_stair_blocks->empty()) {
        return false;
    }

    HashMap<String, Vector<Vector3>> categorized_positions;
    categorized_positions.reserve(static_cast<int32_t>(native_categorized.size()));
    for (const auto &entry : native_categorized) {
        if (native_mesh::NativeBlockClassifier::is_dirt_path_id(entry.first) ||
            native_mesh::NativeBlockClassifier::is_stair_id(entry.first)) {
            return false;
        }

        Vector<Vector3> positions;
        positions.resize(static_cast<int32_t>(entry.second.size()));
        for (std::size_t i = 0; i < entry.second.size(); ++i) {
            positions.set(static_cast<int32_t>(i), entry.second[i]);
        }
        categorized_positions[String::utf8(entry.first.c_str())] = positions;
    }

    FlatChunkBlockBuffer flat_buffer = FlatChunkBlockBuffer::build_from_categorized<ExtraHashT>(
        native_categorized,
        extra_stair_blocks
    );
    if (flat_buffer.total_blocks == 0) {
        return false;
    }

    PackedByteArray occupancy_hash;
    uint32_t occupancy_capacity = 0;
    if (!ChunkOccupancyHashBuilder::build(
            flat_buffer, neighbor_opaque_positions, chunk_origin, occupancy_hash, occupancy_capacity)) {
        return false;
    }

    std::vector<Vector3i> extra_opaque_positions;
    extra_opaque_positions.reserve(neighbor_opaque_positions.size());
    extra_opaque_positions.insert(
        extra_opaque_positions.end(),
        neighbor_opaque_positions.begin(),
        neighbor_opaque_positions.end()
    );

    PackedFloat32Array skylight_values =
        GpuChunkSkylightBuilder::build_block_skylight_values(
            flat_buffer,
            extra_opaque_positions,
            chunk_origin
        );

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<Vector2> uvs;
    std::vector<Color> colors;
    std::vector<int32_t> indices;
    std::vector<uint32_t> type_ids;
    std::vector<uint32_t> face_indices;

    if (!ChunkFaceCullDispatcher::dispatch(
            rd,
            "res://Shaders/chunk_face_cull.glsl",
            flat_buffer,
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
        return false;
    }

    SkylightGrid surface_skylight_grid =
        ChunkSkylightContextBuilder::build_surface_skylight_grid(
            flat_buffer,
            extra_opaque_positions,
            chunk_origin,
            1
        );

    return GpuChunkSurfaceAssembler::assemble_chunk_data(
        categorized_positions,
        flat_buffer,
        vertices,
        normals,
        uvs,
        colors,
        indices,
        type_ids,
        face_indices,
        out_result,
        &surface_skylight_grid,
        chunk_origin,
        chunk_size,
        loaded_neighbor_mask,
        false
    );
}

template bool ChunkMeshGpuBuilder::try_build<Vector3iHash>(
    RenderingDevice *,
    const std::unordered_map<std::string, std::vector<Vector3>> &,
    const std::unordered_set<Vector3i, Vector3iHash> *,
    const Vector3i &,
    int,
    const std::vector<Vector3i> &,
    uint8_t,
    PureChunkData &
);