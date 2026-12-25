#include "chunk_mesh_processor.h"
#include "block_surface_emitter.h"
#include "stair_coord_hash.h"
#include "native_surface_layout.h"
#include "gpu/chunk_face_cull_dispatcher.h"
#include "gpu/gpu_chunk_skylight_builder.h"
#include "gpu/gpu_chunk_surface_assembler.h"
#include "gpu/chunk_skylight_context_builder.h"
#include "../../../../Blocks/block_registry.h"

#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <chrono>
#include <thread>
#include <limits>

using namespace godot;

namespace {
    using NativePositionSet =
        std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash>;

    template <typename HashT>
    NativePositionSet to_native_position_set(const std::unordered_set<Vector3i, HashT> &positions) {
        NativePositionSet native_positions;
        native_positions.reserve(positions.size());
        for (const Vector3i &position : positions) {
            native_positions.emplace(position.x, position.y, position.z);
        }
        return native_positions;
    }

    inline bool is_flags_opaque(uint8_t flags) noexcept {
        return (flags & 0x1u) != 0u &&
               (flags & 0x2u) == 0u &&
               (flags & 0x4u) == 0u;
    }

    inline uint32_t hash_grid_pos(int32_t x, int32_t y, int32_t z) {
        return static_cast<uint32_t>(x) * 73856093u ^
               static_cast<uint32_t>(y) * 19349663u ^
               static_cast<uint32_t>(z) * 83492791u;
    }

    bool build_occupancy_hash(
        const FlatChunkBlockBuffer &flat,
        const std::vector<Vector3i> &neighbor_opaque_positions,
        const Vector3i &chunk_origin,
        PackedByteArray &out_hash,
        uint32_t &out_capacity
    ) {
        if (flat.total_blocks == 0 ||
            flat.total_blocks + neighbor_opaque_positions.size() >
                static_cast<uint32_t>(std::numeric_limits<int32_t>::max() / 8)) {
            return false;
        }

        uint32_t capacity = 1;
        const uint32_t required_capacity =
            static_cast<uint32_t>(flat.total_blocks + neighbor_opaque_positions.size()) * 2u;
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

        auto insert_position = [&](int32_t x, int32_t y, int32_t z) {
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
        };

        for (uint32_t i = 0; i < flat.total_blocks; ++i) {
            insert_position(
                flat.grid_coords_xyz[i * 3u],
                flat.grid_coords_xyz[i * 3u + 1u],
                flat.grid_coords_xyz[i * 3u + 2u]
            );
        }
        for (const Vector3i &pos : neighbor_opaque_positions) {
            insert_position(pos.x - chunk_origin.x, pos.y - chunk_origin.y, pos.z - chunk_origin.z);
        }

        out_hash = cells.to_byte_array();
        out_capacity = capacity;
        return !out_hash.is_empty();
    }
}

bool ChunkMeshProcessor::is_gpu_compute_available() {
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
bool ChunkMeshProcessor::try_process_chunk_gpu(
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
    categorized_positions.reserve(native_categorized.size());
    for (const auto &entry : native_categorized) {
        if (ChunkMeshProcessor::is_dirt_path_id(entry.first) ||
            ChunkMeshProcessor::is_stair_id(entry.first)) {
            return false;
        }

        Vector<Vector3> positions;
        positions.resize(entry.second.size());
        for (size_t i = 0; i < entry.second.size(); ++i) {
            positions.set(static_cast<int>(i), entry.second[i]);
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
    if (!build_occupancy_hash(
            flat_buffer, neighbor_opaque_positions, chunk_origin, occupancy_hash, occupancy_capacity)) {
        return false;
    }

    std::vector<Vector3i> extra_opaque_positions;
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

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk_cpu(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask
) {
    auto start_time = std::chrono::high_resolution_clock::now();

    PureChunkData result;
    if (native_categorized.empty()) return result;

    size_t total_blocks = 0;
    for (const auto &pair : native_categorized) {
        total_blocks += pair.second.size();
    }

    std::unordered_map<Vector3i, uint8_t, Vector3iHash> cell_flags;
    cell_flags.reserve(total_blocks + neighbor_opaque_positions.size());

    std::unordered_set<Vector3i, Vector3iHash> occupied_blocks;
    std::unordered_set<Vector3i, Vector3iHash> dirt_path_blocks;
    std::unordered_set<Vector3i, Vector3iHash> stair_blocks;
    occupied_blocks.reserve(total_blocks + neighbor_opaque_positions.size());

    std::vector<ChunkMeshProcessor::BlockTask> tasks;
    tasks.reserve(native_categorized.size());

    int min_x = 0, max_x = 15;
    int min_y = 0, max_y = 15;
    int min_z = 0, max_z = 15;
    bool has_any_block = false;

    auto update_bounds = [&](const Vector3i &p) {
        if (!has_any_block) {
            min_x = max_x = p.x;
            min_y = max_y = p.y;
            min_z = max_z = p.z;
            has_any_block = true;
        } else {
            if (p.x < min_x) min_x = p.x;
            if (p.x > max_x) max_x = p.x;
            if (p.y < min_y) min_y = p.y;
            if (p.y > max_y) max_y = p.y;
            if (p.z < min_z) min_z = p.z;
            if (p.z > max_z) max_z = p.z;
        }
    };

    for (const auto &pair : native_categorized) {
        const uint8_t type_flag =
            CELL_OCCUPIED |
            (ChunkMeshProcessor::is_dirt_path_id(pair.first) ? CELL_DIRT_PATH : 0u) |
            (ChunkMeshProcessor::is_stair_id(pair.first) ? CELL_STAIR : 0u);

        for (const Vector3 &pos : pair.second) {
            Vector3i grid_pos = ChunkMeshProcessor::to_grid_pos(pos);
            grid_pos.x += chunk_origin.x;
            grid_pos.z += chunk_origin.z;

            cell_flags[grid_pos] |= type_flag;
            occupied_blocks.insert(grid_pos);
            if (type_flag & CELL_DIRT_PATH) dirt_path_blocks.insert(grid_pos);
            if (type_flag & CELL_STAIR) stair_blocks.insert(grid_pos);
            update_bounds(grid_pos);
        }
        tasks.push_back({&pair.first, &pair.second});
    }

    if (extra_stair_blocks != nullptr && !extra_stair_blocks->empty()) {
        stair_blocks.reserve(stair_blocks.size() + extra_stair_blocks->size());
        for (const Vector3i &extra_pos : *extra_stair_blocks) {
            const Vector3i p(
                chunk_origin.x + extra_pos.x,
                chunk_origin.y + extra_pos.y,
                chunk_origin.z + extra_pos.z
            );
            cell_flags[p] |= CELL_STAIR;
            stair_blocks.insert(p);
            update_bounds(p);
        }
    }

    for (const Vector3i &pos : neighbor_opaque_positions) {
        cell_flags[pos] |= CELL_OCCUPIED;
        occupied_blocks.insert(pos);
        update_bounds(pos);
    }

    std::sort(tasks.begin(), tasks.end(), [](const auto &a, const auto &b) {
        return a.positions->size() > b.positions->size();
    });

    SkylightGrid skylight_grid;
    if (has_any_block) {
        skylight_grid.set_bounds(
            Vector3i(min_x, -64, min_z),
            Vector3i(max_x, 320, max_z)
        );
    }
    const auto lighting_start = std::chrono::high_resolution_clock::now();
    skylight_grid.recompute([&cell_flags](const Vector3i &pos) -> bool {
        auto it = cell_flags.find(pos);
        if (it == cell_flags.end()) {
            return false;
        }
        return is_flags_opaque(it->second);
    });
    const auto lighting_end = std::chrono::high_resolution_clock::now();

    const SkylightGrid *grid_ptr = &skylight_grid;
    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();
    const NativePositionSet native_occupied_blocks = to_native_position_set(occupied_blocks);
    const NativePositionSet native_dirt_path_blocks = to_native_position_set(dirt_path_blocks);
    const NativePositionSet native_stair_blocks = to_native_position_set(stair_blocks);
    std::vector<std::vector<PureSurfaceData>> task_outputs(tasks.size());
    const auto surfaces_start = std::chrono::high_resolution_clock::now();

    auto run_task_range = [&](size_t begin_idx, size_t end_idx) {
        for (size_t t = begin_idx; t < end_idx; ++t) {
            task_outputs[t] = BlockSurfaceEmitter::build_block_surfaces(
                *tasks[t].block_id,
                *tasks[t].positions,
                registry_map,
                native_occupied_blocks,
                native_dirt_path_blocks,
                native_stair_blocks,
                grid_ptr,
                chunk_origin,
                chunk_size,
                loaded_neighbor_mask
            );
        }
    };

    // 小規模チャンクではスレッド生成・同期のオーバーヘッドを避ける
    constexpr size_t PARALLEL_BLOCK_THRESHOLD = 1024;
    uint32_t hardware_threads = std::thread::hardware_concurrency();
    uint32_t num_threads = hardware_threads == 0 ? 4 : hardware_threads;

    if (tasks.size() <= 1 || total_blocks < PARALLEL_BLOCK_THRESHOLD || num_threads <= 1) {
        run_task_range(0, tasks.size());
    } else {
        size_t active_threads = std::min<size_t>(num_threads, tasks.size());
        size_t range_size = (tasks.size() + active_threads - 1) / active_threads;
        if (range_size < 1) range_size = 1;

        std::vector<std::jthread> threads;
        threads.reserve(active_threads);

        for (size_t i = 0; i < tasks.size(); i += range_size) {
            size_t end_idx = std::min(i + range_size, tasks.size());
            threads.emplace_back([&run_task_range, i, end_idx]() {
                run_task_range(i, end_idx);
            });
        }
    }

    result.block_surfaces.reserve(tasks.size());
    for (size_t t = 0; t < tasks.size(); ++t) {
        if (!task_outputs[t].empty()) {
            result.block_surfaces.emplace(*tasks[t].block_id, std::move(task_outputs[t]));
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    const auto lighting_ms = std::chrono::duration_cast<std::chrono::milliseconds>(lighting_end - lighting_start).count();
    const auto surfaces_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - surfaces_start).count();

    UtilityFunctions::print(vformat(
        "Chunk build new time (CPU Parallel): %d ms (lighting: %d ms, surfaces: %d ms)",
        static_cast<int>(duration_ms),
        static_cast<int>(lighting_ms),
        static_cast<int>(surfaces_ms)
    ));

    return result;
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk_impl(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> *extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask
) {
    PureChunkData result;
    if (native_categorized.empty()) return result;
    auto start_time = std::chrono::high_resolution_clock::now();

    if (is_gpu_compute_available()) {
        UtilityFunctions::print(vformat("[ChunkMeshProcessor] mesh generate using GPU."));
        RenderingServer *rs = RenderingServer::get_singleton();
        RenderingDevice *rd = rs ? rs->create_local_rendering_device() : nullptr;
        if (rd) {
            bool gpu_ok = try_process_chunk_gpu<ExtraHashT>(
                rd,
                native_categorized,
                extra_stair_blocks,
                chunk_origin,
                chunk_size,
                neighbor_opaque_positions,
                loaded_neighbor_mask,
                result
            );
            memdelete(rd);
            if (gpu_ok) {
                auto end_time = std::chrono::high_resolution_clock::now();
                auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
                UtilityFunctions::print(vformat("[ChunkMeshProcessor] Process Chunk GPU time: %d ms", (int)duration_ms));

                return result;
            }
        }
    }

    UtilityFunctions::print(vformat("[ChunkMeshProcessor] mesh generate using CPU."));

    result = process_chunk_cpu<ExtraHashT>(
        native_categorized, extra_stair_blocks, chunk_origin, chunk_size, neighbor_opaque_positions, loaded_neighbor_mask);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    UtilityFunctions::print(vformat("[ChunkMeshProcessor] Process Chunk CPU time: %d ms", (int)duration_ms));

    return result;
}

Vector3i ChunkMeshProcessor::to_grid_pos(const Vector3 &v) {
    return Vector3i(
        static_cast<int>(std::round(v.x)),
        static_cast<int>(std::round(v.y)),
        static_cast<int>(std::round(v.z))
    );
}

bool ChunkMeshProcessor::is_dirt_path_id(const std::string &block_id) {
    return block_id == "minecraft:dirt_path" ||
        block_id.find("dirt_path") != std::string::npos ||
        block_id.find("DirtPath") != std::string::npos;
}

bool ChunkMeshProcessor::is_stair_id(const std::string &block_id) {
    for (size_t i = 0; i + 4 < block_id.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(block_id[i])) == 's' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 1])) == 't' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 2])) == 'a' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 3])) == 'i' &&
            std::tolower(static_cast<unsigned char>(block_id[i + 4])) == 'r') {
            return true;
        }
    }
    return false;
}

template <typename ExtraHashT>
PureChunkData ChunkMeshProcessor::process_chunk(
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const std::unordered_set<Vector3i, ExtraHashT> &extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask
) {
    return ChunkMeshProcessor::process_chunk_impl<ExtraHashT>(
        native_categorized, &extra_stair_blocks, chunk_origin, chunk_size, neighbor_opaque_positions, loaded_neighbor_mask);
}

template PureChunkData ChunkMeshProcessor::process_chunk<Vector3iHash>(
    const std::unordered_map<std::string, std::vector<Vector3>> &,
    const std::unordered_set<Vector3i, Vector3iHash> &,
    const Vector3i &,
    int,
    const std::vector<Vector3i> &,
    uint8_t
);