#include "chunk_gpu_compute_helper.h"
#include "chunk_face_cull_dispatcher.h"
#include "flat_chunk_buffer.h"

#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <utility>
#include <vector>

using namespace godot;

namespace {
    std::unordered_map<std::string, std::vector<Vector3>> to_native_categorized(
        const HashMap<String, Vector<Vector3>> &categorized_positions
    ) {
        std::unordered_map<std::string, std::vector<Vector3>> native;
        native.reserve(categorized_positions.size());

        for (const auto &entry : categorized_positions) {
            const Vector<Vector3> &src_vec = entry.value;
            if (src_vec.is_empty()) {
                continue;
            }

            std::string b_id(entry.key.utf8().get_data());
            std::vector<Vector3> dst_vec;
            dst_vec.reserve(src_vec.size());
            for (int i = 0; i < src_vec.size(); ++i) {
                dst_vec.push_back(src_vec[i]);
            }
            native[std::move(b_id)] = std::move(dst_vec);
        }

        return native;
    }
}

bool ChunkGpuComputeHelper::is_gpu_compute_available() {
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

bool ChunkGpuComputeHelper::try_parse_chunk_biomes_gpu(
    RenderingDevice *rd,
    const NBTCompound &chunk_nbt,
    int min_section_y,
    int max_section_y,
    std::unordered_map<Vector3i, std::string, Vector3iHash> &out_biomes
) {
    (void)rd;
    (void)chunk_nbt;
    (void)min_section_y;
    (void)max_section_y;
    (void)out_biomes;
    return false;
}

bool ChunkGpuComputeHelper::try_build_chunk_data_gpu(
    RenderingDevice *rd,
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    PureChunkData &out_result
) {
    (void)chunk_origin;
    (void)chunk_size;
    (void)world_stair_blocks;
    (void)stair_mutex;

    if (!rd || categorized_positions.is_empty()) {
        return false;
    }

    std::unordered_map<std::string, std::vector<Vector3>> native_categorized =
        to_native_categorized(categorized_positions);
    if (native_categorized.empty()) {
        return false;
    }

    FlatChunkBlockBuffer flat = FlatChunkBlockBuffer::build_from_categorized<Vector3iHash>(
        native_categorized,
        nullptr
    );
    if (flat.total_blocks == 0) {
        return false;
    }

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<Vector2> uvs;
    std::vector<int32_t> indices;

    if (!ChunkFaceCullDispatcher::dispatch(
            rd,
            "res://Shaders/chunk_face_cull.glsl",
            flat,
            vertices,
            normals,
            uvs,
            indices)) {
        return false;
    }

    if (vertices.empty() || indices.empty()) {
        return false;
    }

    PureSurfaceData surface;
    surface.vertices = std::move(vertices);
    surface.normals = std::move(normals);
    surface.uvs = std::move(uvs);
    surface.indices = std::move(indices);
    surface.vertex_count = static_cast<int>(surface.vertices.size());

    PureChunkData built;
    const std::string &primary_key = native_categorized.begin()->first;
    std::vector<PureSurfaceData> surfaces;
    surfaces.push_back(std::move(surface));
    built.block_surfaces.emplace(primary_key, std::move(surfaces));

    out_result = std::move(built);
    return true;
}