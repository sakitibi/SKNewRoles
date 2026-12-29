#include "chunk_gpu_compute_helper.h"
#include "face_cull/chunk_face_cull_dispatcher.h"
#include "chunk_skylight_context_builder.h"
#include "flat_chunk_buffer.h"
#include "gpu_chunk_skylight_builder.h"
#include "gpu_chunk_surface_assembler.h"
#include "../mesh/chunk_mesh_processor.h"
#include "../../../cycle/skylight/skylight_grid.h"

#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace godot;

namespace {
    std::unordered_map<std::string, std::vector<Vector3>> to_native_categorized(
        const HashMap<String, Vector<Vector3>> &categorized_positions
    ) {
        std::unordered_map<std::string, std::vector<Vector3>> native;
        native.reserve(static_cast<std::size_t>(categorized_positions.size()));

        for (const auto &entry : categorized_positions) {
            const Vector<Vector3> &src_vec = entry.value;
            if (src_vec.is_empty()) {
                continue;
            }

            const CharString utf8 = entry.key.utf8();
            const char *raw_id = utf8.get_data();
            std::string b_id(raw_id != nullptr ? raw_id : "");

            std::vector<Vector3> dst_vec;
            dst_vec.reserve(static_cast<std::size_t>(src_vec.size()));
            for (int i = 0; i < src_vec.size(); ++i) {
                dst_vec.push_back(src_vec[i]);
            }
            native[std::move(b_id)] = std::move(dst_vec);
        }

        return native;
    }

    uint32_t hash_grid_pos(int x, int y, int z) noexcept {
        return (static_cast<uint32_t>(x) * 73856093u) ^
               (static_cast<uint32_t>(y) * 19349663u) ^
               (static_cast<uint32_t>(z) * 83492791u);
    }

    bool build_occupancy_hash(
        const FlatChunkBlockBuffer &flat,
        const std::vector<Vector3i> &neighbor_opaque_positions,
        const Vector3i &chunk_origin,
        PackedByteArray &out_hash,
        uint32_t &out_capacity
    ) {
        const uint64_t total_entries =
            static_cast<uint64_t>(flat.total_blocks) + static_cast<uint64_t>(neighbor_opaque_positions.size());
        if (flat.total_blocks == 0 ||
            total_entries > static_cast<uint64_t>(std::numeric_limits<int32_t>::max() / 8)) {
            return false;
        }

        uint32_t capacity = 1u;
        const uint64_t required_capacity = total_entries * 2u;
        while (static_cast<uint64_t>(capacity) < required_capacity) {
            if (capacity > (std::numeric_limits<uint32_t>::max() >> 1u)) {
                return false;
            }
            capacity <<= 1u;
        }

        if (capacity > static_cast<uint32_t>(std::numeric_limits<int>::max() / 4)) {
            return false;
        }

        PackedInt32Array cells;
        cells.resize(static_cast<int>(capacity * 4u));
        cells.fill(0);
        int *cell_data = cells.ptrw();

        auto insert_position = [&](int x, int y, int z) -> bool {
            uint32_t slot = hash_grid_pos(x, y, z) & (capacity - 1u);
            uint32_t steps = 0u;

            while (cell_data[slot * 4u + 3u] != 0 &&
                   (cell_data[slot * 4u] != x ||
                    cell_data[slot * 4u + 1u] != y ||
                    cell_data[slot * 4u + 2u] != z)) {
                slot = (slot + 1u) & (capacity - 1u);
                ++steps;
                if (steps >= capacity) {
                    return false;
                }
            }

            cell_data[slot * 4u] = x;
            cell_data[slot * 4u + 1u] = y;
            cell_data[slot * 4u + 2u] = z;
            cell_data[slot * 4u + 3u] = 1;
            return true;
        };

        for (uint32_t i = 0; i < flat.total_blocks; ++i) {
            if (!insert_position(
                    flat.grid_coords_xyz[i * 3u],
                    flat.grid_coords_xyz[i * 3u + 1u],
                    flat.grid_coords_xyz[i * 3u + 2u]
                )) {
                return false;
            }
        }

        for (const Vector3i &pos : neighbor_opaque_positions) {
            if (!insert_position(
                    pos.x - chunk_origin.x,
                    pos.y - chunk_origin.y,
                    pos.z - chunk_origin.z
                )) {
                return false;
            }
        }

        out_hash = cells.to_byte_array();
        out_capacity = capacity;
        return !out_hash.is_empty();
    }
}

bool ChunkGpuComputeHelper::is_gpu_compute_available() {
    static std::once_flag availability_check;
    static bool available = false;
    std::call_once(availability_check, []() {
        RenderingServer *rs = RenderingServer::get_singleton();
        if (!rs) {
            return;
        }

        RenderingDevice *rd = rs->create_local_rendering_device();
        if (rd) {
            available = true;
            memdelete(rd);
        }
    });
    return available;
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
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint32_t loaded_neighbor_mask,
    PureChunkData &out_result,
    bool include_collision
) {
    if (!rd || categorized_positions.is_empty() ||
        ChunkSkylightContextBuilder::has_neighbor_stairs(
            categorized_positions,
            chunk_origin,
            world_stair_blocks,
            stair_mutex
        )) {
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
    if (!build_occupancy_hash(
            flat, neighbor_opaque_positions, chunk_origin, occupancy_hash, occupancy_capacity)) {
        return false;
    }

    const int effective_chunk_size = (chunk_size > 0) ? chunk_size : 16;
    std::vector<Vector3i> extra_opaque_positions =
        ChunkSkylightContextBuilder::collect_extra_opaque_positions(
            categorized_positions,
            chunk_origin,
            world_stair_blocks,
            stair_mutex,
            effective_chunk_size
        );
    extra_opaque_positions.reserve(extra_opaque_positions.size() + neighbor_opaque_positions.size());
    extra_opaque_positions.insert(
        extra_opaque_positions.end(),
        neighbor_opaque_positions.begin(),
        neighbor_opaque_positions.end()
    );

    PackedFloat32Array skylight_values = GpuChunkSkylightBuilder::build_block_skylight_values(
        flat,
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
            flat,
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
        ChunkSkylightContextBuilder::build_surface_skylight_grid(flat, extra_opaque_positions, chunk_origin, 1);

    return GpuChunkSurfaceAssembler::assemble_chunk_data(
        categorized_positions,
        flat,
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
        static_cast<uint8_t>(loaded_neighbor_mask & 0xFFu),
        include_collision
    );
}