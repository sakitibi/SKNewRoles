#include "chunk_manager.h"
#include "loader/chunk_loader.h"
#include "chunk_veritier.h"
#include "chunk_spawner.h"
#include "chunk_block_editor.h"
#include "player_finder.h"
#include "chunk_updater.h"
#include "chunk_biome_query.h"
#include "chunk_range_replacer.h"
#include "../../../Blocks/block_mesh_cache.h"
#include "../cycle/indoor_light_controller.h"

#include <godot_cpp/core/object.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cmath>
#include <utility>

using namespace godot;

void ChunkManager::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_chunk_size"), &ChunkManager::get_chunk_size);
    ClassDB::bind_method(D_METHOD("set_chunk_size", "p_size"), &ChunkManager::set_chunk_size);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "chunk_size"), "set_chunk_size", "get_chunk_size");

    ClassDB::bind_method(D_METHOD("get_render_distance"), &ChunkManager::get_render_distance);
    ClassDB::bind_method(D_METHOD("set_render_distance", "p_dist"), &ChunkManager::set_render_distance);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "render_distance"), "set_render_distance", "get_render_distance");

    ClassDB::bind_method(D_METHOD("get_chunk_height"), &ChunkManager::get_chunk_height);
    ClassDB::bind_method(D_METHOD("set_chunk_height", "p_height"), &ChunkManager::set_chunk_height);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "chunk_height"), "set_chunk_height", "get_chunk_height");

    ClassDB::bind_method(D_METHOD("get_base_y_position"), &ChunkManager::get_base_y_position);
    ClassDB::bind_method(D_METHOD("set_base_y_position", "p_y"), &ChunkManager::set_base_y_position);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "base_y_position"), "set_base_y_position", "get_base_y_position");

    ClassDB::bind_method(D_METHOD("get_min_height"), &ChunkManager::get_min_height);
    ClassDB::bind_method(D_METHOD("set_min_height", "p_height"), &ChunkManager::set_min_height);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "min_height"), "set_min_height", "get_min_height");

    ClassDB::bind_method(D_METHOD("get_max_height"), &ChunkManager::get_max_height);
    ClassDB::bind_method(D_METHOD("set_max_height", "p_height"), &ChunkManager::set_max_height);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "max_height"), "set_max_height", "get_max_height");

    ClassDB::bind_method(D_METHOD("has_block_at", "block_pos"), &ChunkManager::has_block_at);
    ClassDB::bind_method(D_METHOD("is_block_solid", "block_pos"), &ChunkManager::is_block_solid);

    ClassDB::bind_method(D_METHOD("get_player_path"), &ChunkManager::get_player_path);
    ClassDB::bind_method(D_METHOD("set_player_path", "p_path"), &ChunkManager::set_player_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "player_path"), "set_player_path", "get_player_path");

    ClassDB::bind_method(D_METHOD("get_region_folder_path"), &ChunkManager::get_region_folder_path);
    ClassDB::bind_method(D_METHOD("set_region_folder_path", "p_path"), &ChunkManager::set_region_folder_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "region_folder_path"), "set_region_folder_path", "get_region_folder_path");

    ClassDB::bind_method(D_METHOD("is_initial_load_complete"), &ChunkManager::is_initial_load_complete);
    ClassDB::bind_method(D_METHOD("verity_initial_collisions"), &ChunkManager::verity_initial_collisions);

    ClassDB::bind_method(D_METHOD("_async_rebuild_adjacent_mesh", "p_userdata"), &ChunkManager::_async_rebuild_adjacent_mesh);
    ClassDB::bind_method(D_METHOD("_on_adjacent_mesh_rebuilt", "p_userdata"), &ChunkManager::_on_adjacent_mesh_rebuilt);

    ClassDB::bind_method(
        D_METHOD("replace_blocks_in_range", "min_pos", "max_pos", "target_block"),
        &ChunkManager::replace_blocks_in_range,
        DEFVAL("stone")
    );

    ClassDB::bind_method(D_METHOD("spawn_falling_block", "spawn_pos", "block_type"), &ChunkManager::spawn_falling_block, DEFVAL("stone"));
    ClassDB::bind_method(D_METHOD("_on_block_landed", "land_pos", "block_type"), &ChunkManager::_on_block_landed);

    ClassDB::bind_method(D_METHOD("_async_load_task", "p_userdata"), &ChunkManager::_async_load_task);
    ClassDB::bind_method(D_METHOD("_on_chunk_collision_loaded", "p_userdata"), &ChunkManager::_on_chunk_collision_loaded);
    ClassDB::bind_method(D_METHOD("_async_build_chunk_mesh", "p_userdata"), &ChunkManager::_async_build_chunk_mesh);
    ClassDB::bind_method(D_METHOD("_on_chunk_mesh_loaded", "p_userdata"), &ChunkManager::_on_chunk_mesh_loaded);
    ClassDB::bind_method(D_METHOD("_safe_preload_block_meshes"), &ChunkManager::_safe_preload_block_meshes);

    ClassDB::bind_method(D_METHOD("get_current_chunk_block_biomes"), &ChunkManager::get_current_chunk_block_biomes);
}

ChunkManager::ChunkManager() {}

ChunkManager::~ChunkManager() {
    loaded_chunks.clear();
    chunk_block_data_map.clear();
    chunk_biome_data_map.clear();
    pending_tasks.clear();
}

void ChunkManager::_exit_tree() {
    indoor_light_controller = nullptr;
    loaded_chunks.clear();
    chunk_block_data_map.clear();
    chunk_biome_data_map.clear();
    pending_tasks.clear();
}

void ChunkManager::_sync_indoor_light_controller() {
    if (Engine::get_singleton()->is_editor_hint() || !is_inside_tree()) {
        return;
    }

    if (indoor_light_controller == nullptr && get_parent() != nullptr) {
        indoor_light_controller = get_parent()->find_child("IndoorLightController", true, false);
    }

    IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(indoor_light_controller);
    if (light_ctrl != nullptr) {
        light_ctrl->set_chunk_manager(this);
    }
}

void ChunkManager::_rebuild_loaded_chunk_meshes() {
    std::vector<Vector2i> coords;
    coords.reserve(loaded_chunks.size());
    for (const KeyValue<Vector2i, Node3D *> &entry : loaded_chunks) {
        coords.push_back(entry.key);
    }
    for (const Vector2i &coord : coords) {
        ChunkBlockEditor::rebuild_chunk_mesh(
            loaded_chunks,
            chunk_block_data_map,
            chunk_size,
            coord
        );
    }
}

void ChunkManager::set_indoor_light_controller(Node *p_controller) {
    indoor_light_controller = p_controller;
    IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(indoor_light_controller);
    if (light_ctrl != nullptr) {
        light_ctrl->set_chunk_manager(this);
    }
}

Node *ChunkManager::get_indoor_light_controller() const {
    return indoor_light_controller;
}

void ChunkManager::spawn_falling_block(const Vector3 &spawn_pos, const String &block_type) {
    ChunkSpawner::spawn_falling_block(this, spawn_pos, block_type);
}

void ChunkManager::_on_block_landed(const Vector3 &land_pos, const String &block_type) {
    UtilityFunctions::print(vformat("[ChunkManager] Block (%s) landed at: ", block_type), land_pos);
    ChunkBlockEditor::add_block_at_world_pos(loaded_chunks, chunk_block_data_map, chunk_size, land_pos, block_type);
    const Vector3i p(
        static_cast<int>(std::floor(land_pos.x)),
        static_cast<int>(std::floor(land_pos.y)),
        static_cast<int>(std::floor(land_pos.z))
    );
    _sync_indoor_light_controller();
    if (IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(indoor_light_controller)) {
        if (light_ctrl->has_method("mark_dirty_range")) {
            light_ctrl->call("mark_dirty_range", p - Vector3i(1, 1, 1), p + Vector3i(1, 1, 1));
        }
    }
    _flush_indoor_skylight(false);
}

Node3D *ChunkManager::find_local_player() {
    return PlayerFinder::find_local_player(this, player_path, player_instance_id);
}

void ChunkManager::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) return;

    set_process(true);
    _sync_indoor_light_controller();

    UtilityFunctions::print("[ChunkManager] _ready() called. Preloading block meshes...");
    call_deferred("_safe_preload_block_meshes");
}

void ChunkManager::_safe_preload_block_meshes() {
    BlockMeshCache::preload_block_meshes();
    UtilityFunctions::print("[ChunkManager] Preload completed successfully on main thread.");
}

void ChunkManager::_check_and_complete_initial_load() {
    if (!initial_load_started || initial_load_complete) {
        return;
    }

    if (pending_tasks.is_empty() && queue_processor.is_queue_empty()) {
        initial_load_complete = true;
        call_deferred("verity_initial_collisions");
        _flush_indoor_skylight(true);
        UtilityFunctions::print("[ChunkManager] All pending chunk tasks finished and applied.");
    }
}

void ChunkManager::_request_async_mesh_rebuild(const Vector2i &coord) {
    ChunkMeshRebuildTaskData *task_data = ChunkBlockEditor::create_mesh_rebuild_task_data(
        loaded_chunks,
        chunk_block_data_map,
        chunk_size,
        coord,
        world_stair_blocks,
        stair_mutex
    );
    if (!task_data) {
        return;
    }

    uint64_t ptr_val = reinterpret_cast<uint64_t>(task_data);
    int64_t task_id = WorkerThreadPool::get_singleton()->add_task(
        Callable(this, "_async_rebuild_adjacent_mesh").bind(ptr_val),
        false
    );
    if (task_id < 0) {
        delete task_data;
        UtilityFunctions::printerr(vformat(
            "[ChunkManager] Failed to queue adjacent mesh rebuild for chunk (%d, %d)",
            coord.x,
            coord.y
        ));
    }
}

void ChunkManager::_async_rebuild_adjacent_mesh(Variant p_userdata) {
    uint64_t ptr_val = p_userdata;
    ChunkMeshRebuildTaskData *task_data = reinterpret_cast<ChunkMeshRebuildTaskData *>(ptr_val);
    if (!task_data) return;

    ChunkBlockEditor::build_mesh_data_background(task_data);
    call_deferred("_on_adjacent_mesh_rebuilt", ptr_val);
}

void ChunkManager::_on_adjacent_mesh_rebuilt(Variant p_userdata) {
    uint64_t ptr_val = p_userdata;
    ChunkMeshRebuildTaskData *task_data = reinterpret_cast<ChunkMeshRebuildTaskData *>(ptr_val);
    if (!task_data) return;

    if (is_inside_tree()) {
        ChunkBlockEditor::apply_rebuilt_mesh_to_scene(loaded_chunks, task_data);
    }
    delete task_data;
}

void ChunkManager::_process(double delta) {
	if (Engine::get_singleton()->is_editor_hint()) return;

	constexpr float CHUNK_UPDATE_INTERVAL = 0.1f;
	chunk_update_timer += static_cast<float>(delta);

	const bool had_queued_items = !queue_processor.is_queue_empty();
	queue_processor.process_queue(this, loaded_chunks, chunk_block_data_map, pending_tasks);

	if (had_queued_items && queue_processor.is_queue_empty() && pending_tasks.is_empty()) {
		_mark_skylight_dirty_chunk(current_chunk_coord);
		_sync_indoor_light_controller();
		IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(indoor_light_controller);
		if (light_ctrl != nullptr) {
			if (light_ctrl->has_method("rebuild_skylight_dirty")) {
				light_ctrl->call("rebuild_skylight_dirty");
			} else {
				light_ctrl->rebuild_skylight();
			}
		}
	}
	_check_and_complete_initial_load();

	Vector3 center_pos = Vector3(0, 0, 0);
	Node3D *player = find_local_player();
	Vector3 player_velocity;

	if (player) {
		center_pos = player->get_global_position();
		if (CharacterBody3D *character = Object::cast_to<CharacterBody3D>(player)) {
			player_velocity = character->get_velocity();
		}
	} else {
		static float log_timer = 0.0f;
		log_timer += delta;
		if (log_timer >= 3.0f) {
			UtilityFunctions::print("[ChunkManager] Searching for player... Operating with fallback center (0,0,0)");
			log_timer = 0.0f;
		}
	}

	auto [native_x, native_z] = calculate_native_chunk_coord(center_pos.x, center_pos.z, chunk_size);
	Vector2i new_chunk_coord = Vector2i(native_x, native_z);

	const bool player_changed_chunk = first_update || new_chunk_coord != current_chunk_coord;
	if (player_changed_chunk) {
		current_chunk_coord = new_chunk_coord;
		UtilityFunctions::print(vformat("[ChunkManager] Player position updated -> Chunk Coord: (%d, %d)", new_chunk_coord.x, new_chunk_coord.y));
	}

	if (first_update || chunk_update_timer >= CHUNK_UPDATE_INTERVAL) {
		first_update = false;
		chunk_update_timer = 0.0f;
		ChunkUpdater::update_chunks_around_player(this, center_pos, player_velocity);
		if (!pending_tasks.is_empty() || !queue_processor.is_queue_empty()) {
			initial_load_started = true;
		}
	}
}

void ChunkManager::unload_chunk(const Vector2i &coord) {
    if (!loaded_chunks.has(coord)) return;

    Node3D *chunk_node = loaded_chunks[coord];
    loaded_chunks.erase(coord);
    chunk_block_data_map.erase(coord);
    chunk_biome_data_map.erase(coord);

    if (chunk_node) {
        chunk_node->queue_free();
    }
    for (const Vector2i &neighbor : {
            Vector2i(coord.x - 1, coord.y),
            Vector2i(coord.x + 1, coord.y),
            Vector2i(coord.x, coord.y - 1),
            Vector2i(coord.x, coord.y + 1)}) {
        _request_async_mesh_rebuild(neighbor);
    }
    _mark_skylight_dirty_chunk(coord);
    UtilityFunctions::print(vformat("[ChunkManager] Chunk (%d, %d) unloaded.", coord.x, coord.y));
}

bool ChunkManager::has_block_at(const Vector3i &block_pos) const {
    if (chunk_size <= 0.0f) {
        return false;
    }

    auto [cx, cz] = calculate_native_chunk_coord(
        static_cast<float>(block_pos.x),
        static_cast<float>(block_pos.z),
        chunk_size
    );
    Vector2i chunk_coord(cx, cz);

    if (!chunk_block_data_map.has(chunk_coord)) {
        return false;
    }

    const HashMap<String, Vector<Vector3>> &block_map = chunk_block_data_map[chunk_coord];
    const int local_x = block_pos.x - static_cast<int>(std::round(cx * chunk_size));
    const int local_y = block_pos.y - static_cast<int>(std::round(base_y_position));
    const int local_z = block_pos.z - static_cast<int>(std::round(cz * chunk_size));

    for (const KeyValue<String, Vector<Vector3>> &kv : block_map) {
        const Vector<Vector3> &positions = kv.value;
        for (int i = 0; i < positions.size(); ++i) {
            const Vector3 &p = positions[i];
            if (static_cast<int>(std::round(p.x)) == local_x &&
                static_cast<int>(std::round(p.y)) == local_y &&
                static_cast<int>(std::round(p.z)) == local_z) {
                return true;
            }
        }
    }

    return false;
}

void ChunkManager::_mark_skylight_dirty_chunk(const Vector2i &coord) {
	_sync_indoor_light_controller();
	IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(indoor_light_controller);
	if (light_ctrl == nullptr) {
		return;
	}

	const int cs = std::max(1, static_cast<int>(std::floor(chunk_size)));
	const int x0 = coord.x * cs;
	const int z0 = coord.y * cs;
	const int x1 = x0 + cs - 1;
	const int z1 = z0 + cs - 1;
	const int y0 = static_cast<int>(std::floor(min_height));
	const int y1 = static_cast<int>(std::floor(max_height));

	if (light_ctrl->has_method("mark_dirty_range")) {
		light_ctrl->call("mark_dirty_range", Vector3i(x0, y0, z0), Vector3i(x1, y1, z1));
	}
}

void ChunkManager::_flush_indoor_skylight(bool force_full_rebuild) {
    _sync_indoor_light_controller();
    IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(indoor_light_controller);
    if (light_ctrl == nullptr) {
        return;
    }

    if (!force_full_rebuild && light_ctrl->has_method("rebuild_skylight_dirty")) {
        light_ctrl->call("rebuild_skylight_dirty");
    } else {
        light_ctrl->rebuild_skylight();
    }
}

void ChunkManager::_rebuild_indoor_skylight() {
    _flush_indoor_skylight(false);
}

void ChunkManager::replace_blocks_in_range(const Vector3 &min_pos, const Vector3 &max_pos, const String &target_block) {
    ChunkRangeReplacer::replace_blocks_in_range(
        min_pos,
        max_pos,
        target_block,
        chunk_size,
        persistent_block_overrides,
        chunk_block_data_map
    );

    const float min_x = std::min(min_pos.x, max_pos.x);
    const float max_x = std::max(min_pos.x, max_pos.x);
    const float min_z = std::min(min_pos.z, max_pos.z);
    const float max_z = std::max(min_pos.z, max_pos.z);

    if (chunk_size > 0.0f) {
        const auto [min_cx, min_cz] = calculate_native_chunk_coord(min_x, min_z, chunk_size);
        const auto [max_cx, max_cz] = calculate_native_chunk_coord(max_x, max_z, chunk_size);

        for (int cz = min_cz; cz <= max_cz; ++cz) {
            for (int cx = min_cx; cx <= max_cx; ++cx) {
                const Vector2i coord(cx, cz);
                if (!loaded_chunks.has(coord) && !chunk_block_data_map.has(coord)) {
                    continue;
                }
                _mark_skylight_dirty_chunk(coord);
                if (loaded_chunks.has(coord)) {
                    _request_async_mesh_rebuild(coord);
                }
            }
        }
    }

    _flush_indoor_skylight(false);
}

bool ChunkManager::is_block_solid(const Vector3i &block_pos) const {
    return has_block_at(block_pos);
}

Dictionary ChunkManager::get_current_chunk_block_biomes() {
    Vector3 center_pos = Vector3(0.0f, 0.0f, 0.0f);
    if (Node3D *player = find_local_player()) {
        center_pos = player->get_global_position();
    }
    return ChunkBiomeQuery::get_chunk_block_biomes(center_pos, chunk_size, chunk_biome_data_map);
}

void ChunkManager::_apply_persistent_overrides_to_chunk(const Vector2i &coord) {
    ChunkRangeReplacer::apply_overrides_to_chunk(
        coord,
        persistent_block_overrides,
        chunk_block_data_map
    );
}

void ChunkManager::_async_load_task(Variant p_userdata) {
    uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (!data) return;

    ChunkLoader::async_load_collision_worker(data);

    call_deferred("_on_chunk_collision_loaded", ptr_val);
}

void ChunkManager::_on_chunk_collision_loaded(Variant p_userdata) {
    uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (!data) return;

    Vector2i coord = data->coord;

    if (data->has_data) {
        chunk_biome_data_map[coord] = data->block_biomes;
        chunk_block_data_map[coord] = data->categorized_positions;
        Node3D *chunk_node = ChunkLoader::create_collision_chunk_node(
            coord,
            chunk_size,
            data->collision_faces
        );
        add_child(chunk_node);
        loaded_chunks[coord] = chunk_node;
        _mark_skylight_dirty_chunk(coord);
        initial_load_started = true;

        int64_t task_id = WorkerThreadPool::get_singleton()->add_task(
            Callable(this, "_async_build_chunk_mesh").bind(ptr_val),
            false
        );
        if (task_id < 0) {
            pending_tasks.erase(coord);
            delete data;
            UtilityFunctions::printerr(vformat(
                "[ChunkManager] Failed to queue mesh task for chunk (%d, %d)",
                coord.x,
                coord.y
            ));
            return;
        }
        pending_tasks[coord] = task_id;
    } else {
        pending_tasks.erase(coord);
        delete data;
    }
}

void ChunkManager::_async_build_chunk_mesh(Variant p_userdata) {
    uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (!data) return;

    ChunkLoader::async_build_mesh_worker(data);
    call_deferred("_on_chunk_mesh_loaded", ptr_val);
}

void ChunkManager::_on_chunk_mesh_loaded(Variant p_userdata) {
    uint64_t ptr_val = p_userdata;
    ChunkLoadData *data = reinterpret_cast<ChunkLoadData *>(ptr_val);
    if (!data) return;

    queue_processor.push_completed_data(data);
}

void ChunkManager::verity_initial_collisions() {
    UtilityFunctions::print("[ChunkManager] Verifying initial collisions on main thread...");
    ChunkVeritier::verity_initial_collisions(chunk_block_data_map);
}

void ChunkManager::set_chunk_size(float p_size) { chunk_size = p_size; }
float ChunkManager::get_chunk_size() const { return chunk_size; }

bool ChunkManager::is_initial_load_complete() const { return initial_load_complete; }
void ChunkManager::set_initial_load_complete(bool complete) { initial_load_complete = complete; }

void ChunkManager::set_render_distance(int p_dist) { render_distance = p_dist; }
int ChunkManager::get_render_distance() const { return render_distance; }

void ChunkManager::set_chunk_height(float p_height) { chunk_height = p_height; }
float ChunkManager::get_chunk_height() const { return chunk_height; }

void ChunkManager::set_base_y_position(float p_y) { base_y_position = p_y; }
float ChunkManager::get_base_y_position() const { return base_y_position; }

void ChunkManager::set_min_height(float p_height) { min_height = p_height; }
float ChunkManager::get_min_height() const { return min_height; }

void ChunkManager::set_max_height(float p_height) { max_height = p_height; }
float ChunkManager::get_max_height() const { return max_height; }

void ChunkManager::set_player_path(const NodePath &p_path) { player_path = p_path; }
NodePath ChunkManager::get_player_path() const { return player_path; }

void ChunkManager::set_region_folder_path(const String &p_path) { region_folder_path = p_path; }
String ChunkManager::get_region_folder_path() const { return region_folder_path; }