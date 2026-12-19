#include "chunk_gpu_compute_helper.h"
#include "chunk_face_cull_dispatcher.h"
#include "flat_chunk_buffer.h"
#include "../block_surface_emitter.h"
#include "../chunk_mesh_processor.h"
#include "../../chunk_collision_builder.h"
#include "../../../../../Blocks/block_registry.h"

#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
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

    uint32_t hash_grid_pos(int32_t x, int32_t y, int32_t z) {
        return static_cast<uint32_t>(x) * 73856093u ^
               static_cast<uint32_t>(y) * 19349663u ^
               static_cast<uint32_t>(z) * 83492791u;
    }

    bool build_occupancy_hash(
        const FlatChunkBlockBuffer &flat,
        PackedByteArray &out_hash,
        uint32_t &out_capacity
    ) {
        if (flat.total_blocks == 0 ||
            flat.total_blocks > static_cast<uint32_t>(std::numeric_limits<int32_t>::max() / 8)) {
            return false;
        }

        uint32_t capacity = 1;
        const uint32_t required_capacity = flat.total_blocks * 2u;
        while (capacity < required_capacity) {
            capacity <<= 1u;
        }

        if (capacity > static_cast<uint32_t>(std::numeric_limits<int32_t>::max() / 4)) {
            return false;
        }

        PackedInt32Array cells;
        cells.resize(static_cast<int32_t>(capacity * 4u));
        cells.fill(0);
        int32_t *cell_data = cells.ptrw();

        for (uint32_t i = 0; i < flat.total_blocks; ++i) {
            const int32_t x = flat.grid_coords_xyz[i * 3u];
            const int32_t y = flat.grid_coords_xyz[i * 3u + 1u];
            const int32_t z = flat.grid_coords_xyz[i * 3u + 2u];
            uint32_t slot = hash_grid_pos(x, y, z) & (capacity - 1u);

            while (cell_data[slot * 4u + 3u] != 0 &&
                   (cell_data[slot * 4u] != x ||
                    cell_data[slot * 4u + 1u] != y ||
                    cell_data[slot * 4u + 2u] != z)) {
                slot = (slot + 1u) & (capacity - 1u);
            }

            cell_data[slot * 4u] = x;
            cell_data[slot * 4u + 1u] = y;
            cell_data[slot * 4u + 2u] = z;
            cell_data[slot * 4u + 3u] = 1;
        }

        out_hash = cells.to_byte_array();
        out_capacity = capacity;
        return !out_hash.is_empty();
    }

    bool has_neighbor_stairs(
        const HashMap<String, Vector<Vector3>> &categorized_positions,
        const Vector3i &chunk_origin,
        const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
        const std::shared_ptr<std::mutex> &stair_mutex
    ) {
        if (!world_stair_blocks) {
            return false;
        }
        if (!stair_mutex) {
            return true;
        }

        bool has_positions = false;
        Vector3i min_pos;
        Vector3i max_pos;
        for (const auto &entry : categorized_positions) {
            for (int i = 0; i < entry.value.size(); ++i) {
                const Vector3 &pos = entry.value[i];
                Vector3i grid_pos(
                    static_cast<int>(std::round(pos.x)),
                    static_cast<int>(std::round(pos.y)),
                    static_cast<int>(std::round(pos.z))
                );
                if (!has_positions) {
                    min_pos = grid_pos;
                    max_pos = grid_pos;
                    has_positions = true;
                } else {
                    min_pos.x = std::min(min_pos.x, grid_pos.x);
                    min_pos.y = std::min(min_pos.y, grid_pos.y);
                    min_pos.z = std::min(min_pos.z, grid_pos.z);
                    max_pos.x = std::max(max_pos.x, grid_pos.x);
                    max_pos.y = std::max(max_pos.y, grid_pos.y);
                    max_pos.z = std::max(max_pos.z, grid_pos.z);
                }
            }
        }
        if (!has_positions) {
            return false;
        }

        const int min_x = chunk_origin.x + min_pos.x - 1;
        const int min_y = chunk_origin.y + min_pos.y - 1;
        const int min_z = chunk_origin.z + min_pos.z - 1;
        const int max_x = chunk_origin.x + max_pos.x + 1;
        const int max_y = chunk_origin.y + max_pos.y + 1;
        const int max_z = chunk_origin.z + max_pos.z + 1;

        std::lock_guard<std::mutex> lock(*stair_mutex);
        if (world_stair_blocks->empty()) {
            return false;
        }
        for (const Vector3i &stair_pos : *world_stair_blocks) {
            if (stair_pos.x >= min_x && stair_pos.x <= max_x &&
                stair_pos.y >= min_y && stair_pos.y <= max_y &&
                stair_pos.z >= min_z && stair_pos.z <= max_z) {
                return true;
            }
        }
        return false;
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
    (void)chunk_size;

    if (!rd || categorized_positions.is_empty() ||
        has_neighbor_stairs(categorized_positions, chunk_origin, world_stair_blocks, stair_mutex)) {
        return false;
    }

    std::unordered_map<std::string, std::vector<Vector3>> native_categorized =
        to_native_categorized(categorized_positions);
    if (native_categorized.empty()) {
        return false;
    }

    for (const auto &entry : native_categorized) {
        if (ChunkMeshProcessor::is_stair_id(entry.first) ||
            ChunkMeshProcessor::is_dirt_path_id(entry.first)) {
            return false;
        }
    }

    FlatChunkBlockBuffer flat = FlatChunkBlockBuffer::build_from_categorized<Vector3iHash>(
        native_categorized,
        nullptr
    );
    if (flat.total_blocks == 0) {
        return false;
    }

    PackedByteArray occupancy_hash;
    uint32_t occupancy_capacity = 0;
    if (!build_occupancy_hash(flat, occupancy_hash, occupancy_capacity)) {
        return false;
    }

    std::vector<Vector3> vertices;
    std::vector<Vector3> normals;
    std::vector<Vector2> uvs;
    std::vector<int32_t> indices;
    std::vector<uint32_t> type_ids;
    std::vector<uint32_t> face_indices;

    if (!ChunkFaceCullDispatcher::dispatch(
            rd,
            "res://Shaders/chunk_face_cull.glsl",
            flat,
            occupancy_hash,
            occupancy_capacity,
            vertices,
            normals,
            uvs,
            indices,
            type_ids,
            face_indices)) {
        return false;
    }
    if (vertices.empty() || indices.empty() ||
        vertices.size() != normals.size() ||
        vertices.size() != uvs.size() ||
        vertices.size() != type_ids.size() ||
        vertices.size() != face_indices.size() ||
        indices.size() % 6 != 0) {
        return false;
    }

    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();
    std::vector<std::vector<Ref<Material>>> type_materials(flat.block_type_names.size());
    static constexpr uint32_t shader_to_material_face[6] = {4, 5, 0, 1, 2, 3};
    for (size_t type_id = 0; type_id < flat.block_type_names.size(); ++type_id) {
        String scene_path = BlockSurfaceEmitter::resolve_scene_path(
            flat.block_type_names[type_id],
            registry_map
        );
        BlockMeshData mesh_data = BlockMeshCache::get_block_mesh_data(scene_path);
        type_materials[type_id].resize(6);
        for (int face = 0; face < 6; ++face) {
            type_materials[type_id][face] = BlockSurfaceEmitter::resolve_face_material(
                mesh_data,
                shader_to_material_face[face]
            );
        }
    }

    std::unordered_map<Material *, PureSurfaceData> merged_surfaces;
    for (size_t quad = 0; quad < indices.size(); quad += 6) {
        const int32_t first_vertex = indices[quad];
        if (first_vertex < 0 || static_cast<size_t>(first_vertex) >= vertices.size()) {
            return false;
        }

        const uint32_t type_id = type_ids[first_vertex];
        const uint32_t face_index = face_indices[first_vertex];
        if (type_id >= type_materials.size() || face_index >= 6) {
            return false;
        }

        Ref<Material> material = type_materials[type_id][face_index];
        if (material.is_null()) {
            material = BlockMeshCache::get_default_material();
        }
        if (material.is_null()) {
            return false;
        }

        PureSurfaceData &surface = merged_surfaces[material.ptr()];
        surface.material = material;
        const int32_t base_index = surface.vertex_count;

        for (size_t corner = 0; corner < 4; ++corner) {
            const int32_t source_index = first_vertex + static_cast<int32_t>(corner);
            if (source_index < 0 || static_cast<size_t>(source_index) >= vertices.size() ||
                type_ids[source_index] != type_id ||
                face_indices[source_index] != face_index) {
                return false;
            }
            surface.vertices.push_back(vertices[source_index]);
            surface.normals.push_back(normals[source_index]);
            surface.uvs.push_back(uvs[source_index]);
        }

        for (size_t corner = 0; corner < 6; ++corner) {
            const int32_t source_index = indices[quad + corner];
            if (source_index < first_vertex || source_index >= first_vertex + 4) {
                return false;
            }
            surface.indices.push_back(base_index + source_index - first_vertex);
        }
        surface.vertex_count += 4;
    }

    PureChunkData built;
    std::vector<PureSurfaceData> surfaces;
    surfaces.reserve(merged_surfaces.size());
    for (auto &entry : merged_surfaces) {
        surfaces.push_back(std::move(entry.second));
    }
    built.block_surfaces.emplace("__gpu_chunk_mesh__", std::move(surfaces));
    built.collision_faces = ChunkCollisionBuilder::build_collision_faces(categorized_positions);
    out_result = std::move(built);
    return true;
}