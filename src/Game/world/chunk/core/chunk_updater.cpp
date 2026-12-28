#include "chunk_updater.h"
#include "chunk_manager.h"

#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <vector>

using namespace godot;

void ChunkUpdater::update_chunks_around_player(
    ChunkManager *manager,
    const Vector3 &center_pos,
    const Vector3 &player_velocity
) {
    auto start_time = std::chrono::high_resolution_clock::now();

    if (!manager) return;

    float chunk_size = manager->get_chunk_size();
    if (chunk_size <= 0.0f) {
        UtilityFunctions::printerr("[ChunkManager] Cannot update chunks with a non-positive chunk size.");
        return;
    }
    int render_distance = manager->get_render_distance();

    Vector2i player_coord = Vector2i(
        std::floor(center_pos.x / chunk_size),
        std::floor(center_pos.z / chunk_size)
    );

    HashSet<Vector2i> required_chunks;
    for (int x = -render_distance; x <= render_distance; ++x) {
        for (int z = -render_distance; z <= render_distance; ++z) {
            required_chunks.insert(player_coord + Vector2i(x, z));
        }
    }

    Vector2 normalized_velocity(player_velocity.x, player_velocity.z);
    if (normalized_velocity.length_squared() > 0.01f) {
        normalized_velocity = normalized_velocity.normalized();
        const Vector2 lateral(-normalized_velocity.y, normalized_velocity.x);
        constexpr int LOOKAHEAD_CHUNKS = 3;
        for (int step = 1; step <= LOOKAHEAD_CHUNKS; ++step) {
            const Vector2i forward_offset(
                static_cast<int>(std::round(normalized_velocity.x * step)),
                static_cast<int>(std::round(normalized_velocity.y * step))
            );
            const Vector2i side_offset(
                static_cast<int>(std::round(lateral.x)),
                static_cast<int>(std::round(lateral.y))
            );
            required_chunks.insert(player_coord + forward_offset);
            required_chunks.insert(player_coord + forward_offset + side_offset);
            required_chunks.insert(player_coord + forward_offset - side_offset);
        }
    }

    auto &loaded_chunks = manager->get_loaded_chunks();
    auto &pending_tasks = manager->get_pending_tasks();

    Vector<Vector2i> chunks_to_unload;
    for (const KeyValue<Vector2i, Node3D *> &E : loaded_chunks) {
        if (!required_chunks.has(E.key)) {
            chunks_to_unload.push_back(E.key);
        }
    }

    for (int i = 0; i < chunks_to_unload.size(); ++i) {
        manager->unload_chunk(chunks_to_unload[i]);
    }

    std::vector<Vector2i> ordered_chunks;
    ordered_chunks.reserve(required_chunks.size());
    for (const Vector2i &coord : required_chunks) {
        ordered_chunks.push_back(coord);
    }
    std::sort(ordered_chunks.begin(), ordered_chunks.end(), [&player_coord, &normalized_velocity](const Vector2i &a, const Vector2i &b) {
        auto loading_priority = [&player_coord, &normalized_velocity](const Vector2i &coord) {
            const float dx = static_cast<float>(coord.x - player_coord.x);
            const float dz = static_cast<float>(coord.y - player_coord.y);
            const float distance_squared = dx * dx + dz * dz;
            const float forward_distance = std::max(0.0f, dx * normalized_velocity.x + dz * normalized_velocity.y);
            return distance_squared - 2.5f * forward_distance;
        };
        const float priority_a = loading_priority(a);
        const float priority_b = loading_priority(b);
        if (priority_a != priority_b) {
            return priority_a < priority_b;
        }
        const int distance_a = (a.x - player_coord.x) * (a.x - player_coord.x) +
            (a.y - player_coord.y) * (a.y - player_coord.y);
        const int distance_b = (b.x - player_coord.x) * (b.x - player_coord.x) +
            (b.y - player_coord.y) * (b.y - player_coord.y);
        if (distance_a != distance_b) {
            return distance_a < distance_b;
        }
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    });

    int requested = 0;
    for (const Vector2i &coord : ordered_chunks) {
        if (!loaded_chunks.has(coord) && !pending_tasks.has(coord)) {
            if (pending_tasks.size() >= manager->get_max_pending_chunk_tasks()) {
                break;
            }
            load_chunk(manager, coord);
            requested++;
        }
    }

    if (requested > 0 || !chunks_to_unload.is_empty()) {
        UtilityFunctions::print(vformat("[ChunkManager] Chunk update status: requested=%d / pending=%d / loaded=%d",
            requested, pending_tasks.size(), loaded_chunks.size()));

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
        UtilityFunctions::print(vformat("Chunk update time: %d ms", (int)duration_ms));
    }
}

void ChunkUpdater::load_chunk(ChunkManager *manager, const Vector2i &coord) {
    if (!manager) return;

    auto &loaded_chunks = manager->get_loaded_chunks();
    auto &pending_tasks = manager->get_pending_tasks();

    if (loaded_chunks.has(coord) || pending_tasks.has(coord)) return;

    UtilityFunctions::print(vformat("[ChunkManager] Queueing chunk task for coord: (%d, %d)", coord.x, coord.y));

    ChunkLoadData *load_data = new ChunkLoadData();
    load_data->coord = coord;
    load_data->chunk_size = manager->get_chunk_size();
    load_data->chunk_height = manager->get_chunk_height();
    load_data->base_y_position = manager->get_base_y_position();
    load_data->min_height = manager->get_min_height();
    load_data->max_height = manager->get_max_height();
    load_data->region_folder_path = manager->get_region_folder_path();
    load_data->world_stair_blocks = manager->get_world_stair_blocks();
    load_data->stair_mutex = manager->get_stair_mutex();
    load_data->is_initial_load = !manager->is_initial_load_complete();

    const auto &block_data_map = manager->get_chunk_block_data_map();
    const int chunk_origin_y = static_cast<int>(std::round(load_data->base_y_position));
    uint32_t neighbor_mask = 0u;
    int bit_index = 0;

    for (int dz = -1; dz <= 1; ++dz) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dz == 0) {
                continue;
            }
            const Vector2i neighbor_coord(coord.x + dx, coord.y + dz);
            if (block_data_map.has(neighbor_coord)) {
                neighbor_mask |= (1u << bit_index);
                const int n_origin_x = static_cast<int>(std::round(neighbor_coord.x * load_data->chunk_size));
                const int n_origin_z = static_cast<int>(std::round(neighbor_coord.y * load_data->chunk_size));
                const HashMap<String, Vector<Vector3>> &neighbor_blocks = block_data_map[neighbor_coord];
                for (const KeyValue<String, Vector<Vector3>> &entry : neighbor_blocks) {
                    for (const Vector3 &pos : entry.value) {
                        load_data->neighbor_opaque_positions.emplace_back(
                            n_origin_x + static_cast<int>(std::round(pos.x)),
                            chunk_origin_y + static_cast<int>(std::round(pos.y)),
                            n_origin_z + static_cast<int>(std::round(pos.z))
                        );
                    }
                }
            }
            ++bit_index;
        }
    }
    load_data->loaded_neighbor_mask = neighbor_mask;

    uint64_t ptr_val = reinterpret_cast<uint64_t>(load_data);

    int64_t task_id = WorkerThreadPool::get_singleton()->add_task(
        Callable(manager, "_async_load_task").bind(ptr_val),
        true
    );

    if (task_id < 0) {
        delete load_data;
        UtilityFunctions::printerr(vformat("[ChunkManager] Failed to queue chunk task for coord: (%d, %d)", coord.x, coord.y));
        return;
    }

    pending_tasks[coord] = task_id;
}