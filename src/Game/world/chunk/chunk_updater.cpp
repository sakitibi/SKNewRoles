#include "chunk_updater.h"
#include "chunk_manager.h"

#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <vector>

using namespace godot;

void ChunkUpdater::update_chunks_around_player(ChunkManager *manager, const Vector3 &center_pos) {
    auto start_time = std::chrono::high_resolution_clock::now();

    if (!manager) return;

    float chunk_size = manager->get_chunk_size();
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
    std::sort(ordered_chunks.begin(), ordered_chunks.end(), [&player_coord](const Vector2i &a, const Vector2i &b) {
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

    uint64_t ptr_val = reinterpret_cast<uint64_t>(load_data);

    int64_t task_id = WorkerThreadPool::get_singleton()->add_task(
        Callable(manager, "_async_load_task").bind(ptr_val),
        false
    );

    if (task_id < 0) {
        delete load_data;
        UtilityFunctions::printerr(vformat("[ChunkManager] Failed to queue chunk task for coord: (%d, %d)", coord.x, coord.y));
        return;
    }

    pending_tasks[coord] = task_id;
}