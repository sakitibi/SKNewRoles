#include "chunk_manager.h"
#include "../collision/chunk_veritier.h"
#include "../edit/chunk_spawner.h"
#include "../edit/chunk_block_editor.h"
#include "player_finder.h"
#include "chunk_updater.h"
#include "../query/chunk_biome_query.h"
#include "../../../../Blocks/block_mesh_cache.h"

#include <godot_cpp/core/object.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cmath>
#include <vector>

using namespace godot;

namespace {
    void log_ceiling_light_for_player(Node *light_controller, Node3D *player) {
        if (light_controller == nullptr || player == nullptr) {
            return;
        }
        if (light_controller->has_method("set_debug_logs_enabled")) {
            light_controller->call("set_debug_logs_enabled", true);
        }
        if (light_controller->has_method("log_ceiling_light_at_world_pos")) {
            light_controller->call("log_ceiling_light_at_world_pos", player->get_global_position());
        }
    }
}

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
    mesh_worker_runner_.stop();
    loaded_chunks.clear();
    chunk_block_data_map.clear();
    chunk_biome_data_map.clear();
    pending_tasks.clear();
}

void ChunkManager::_exit_tree() {
    mesh_worker_runner_.stop();
    indoor_light_controller = nullptr;
    loaded_chunks.clear();
    chunk_block_data_map.clear();
    chunk_biome_data_map.clear();
    pending_tasks.clear();
}

void ChunkManager::_sync_indoor_light_controller() {
    ChunkLightSync::sync_controller(this, indoor_light_controller);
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

void ChunkManager::_rebuild_adjacent_loaded_meshes(const std::vector<Vector2i> &coords) {
    if (coords.empty() || loaded_chunks.is_empty()) {
        return;
    }

    HashSet<Vector2i> newly_processed;
    for (const Vector2i &c : coords) {
        newly_processed.insert(c);
    }

    HashSet<Vector2i> neighbors_to_rebuild;
    for (const Vector2i &c : coords) {
        for (int dz = -1; dz <= 1; ++dz) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dz == 0) {
                    continue;
                }
                const Vector2i n_coord(c.x + dx, c.y + dz);
                if (!newly_processed.has(n_coord) && loaded_chunks.has(n_coord)) {
                    neighbors_to_rebuild.insert(n_coord);
                }
            }
        }
    }

    for (const Vector2i &n_coord : neighbors_to_rebuild) {
        _request_async_mesh_rebuild(n_coord);
    }
}

void ChunkManager::set_indoor_light_controller(Node *p_controller) {
    indoor_light_controller = p_controller;
    if (indoor_light_controller != nullptr) {
        indoor_light_controller->call("set_chunk_manager", this);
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
    ChunkLightSync::mark_dirty_world_range(
        this,
        indoor_light_controller,
        p - Vector3i(1, 1, 1),
        p + Vector3i(1, 1, 1)
    );
    _flush_indoor_skylight(false);
}

Node3D *ChunkManager::find_local_player() {
    return PlayerFinder::find_local_player(this, player_path, player_instance_id);
}

void ChunkManager::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) return;

    mesh_worker_runner_.start();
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
        log_ceiling_light_for_player(indoor_light_controller, find_local_player());
        UtilityFunctions::print("[ChunkManager] All pending chunk tasks finished and applied.");
    }
}

void ChunkManager::_request_async_mesh_rebuild(const Vector2i &coord) {
    ChunkAsyncMeshCoordinator::request_rebuild(
        this,
        "_async_rebuild_adjacent_mesh",
        loaded_chunks,
        chunk_block_data_map,
        chunk_size,
        coord,
        world_stair_blocks,
        stair_mutex
    );
}

void ChunkManager::_async_rebuild_adjacent_mesh(Variant p_userdata) {
    ChunkAsyncMeshCoordinator::run_background_build(this, "_on_adjacent_mesh_rebuilt", p_userdata);
}

void ChunkManager::_on_adjacent_mesh_rebuilt(Variant p_userdata) {
    ChunkAsyncMeshCoordinator::apply_completed_build(this, loaded_chunks, p_userdata);
}

void ChunkManager::_drain_worker_mesh_results() {
    mesh_build_queue_.drain_results(drained_worker_results_, 4);
    for (const ChunkBuildResult &item : drained_worker_results_) {
        const Vector2i chunk_coord_2d(item.chunk_coord.x, item.chunk_coord.z);
        if (!loaded_chunks.has(chunk_coord_2d)) {
            continue;
        }
        Node3D *chunk_node = loaded_chunks[chunk_coord_2d];
        if (chunk_node != nullptr) {
            ChunkMeshBuilder::apply_chunk_data_to_node(chunk_node, item.data);
        }
    }
}

void ChunkManager::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) return;

    constexpr float CHUNK_UPDATE_INTERVAL = 0.1f;
    chunk_update_timer += static_cast<float>(delta);

    _drain_worker_mesh_results();

    std::vector<Vector2i> processed_coords;
    queue_processor.process_queue(
        this,
        chunk_size,
        loaded_chunks,
        chunk_block_data_map,
        pending_tasks,
        &processed_coords
    );

    if (!processed_coords.empty()) {
        ChunkLightSync::mark_dirty_chunks_around(
            this,
            indoor_light_controller,
            processed_coords,
            1,
            chunk_size,
            min_height,
            max_height
        );
        _flush_indoor_skylight(false);
        _rebuild_adjacent_loaded_meshes(processed_coords);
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

    const Vector2i new_chunk_coord = ChunkBlockQuery::to_chunk_coord(center_pos.x, center_pos.z, chunk_size);
    const bool player_changed_chunk = first_update || new_chunk_coord != current_chunk_coord;
    if (player_changed_chunk) {
        current_chunk_coord = new_chunk_coord;
        UtilityFunctions::print(vformat("[ChunkManager] Player position updated -> Chunk Coord: (%d, %d)", new_chunk_coord.x, new_chunk_coord.y));
        log_ceiling_light_for_player(indoor_light_controller, player);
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
    return ChunkBlockQuery::has_block_at(chunk_block_data_map, block_pos, chunk_size, base_y_position);
}

void ChunkManager::_mark_skylight_dirty_chunk(const Vector2i &coord) {
    ChunkLightSync::mark_dirty_chunk(
        this,
        indoor_light_controller,
        coord,
        chunk_size,
        min_height,
        max_height
    );
}

void ChunkManager::_flush_indoor_skylight(bool force_full_rebuild) {
    ChunkLightSync::flush_skylight(this, indoor_light_controller, force_full_rebuild);
}

void ChunkManager::_rebuild_indoor_skylight() {
    _flush_indoor_skylight(false);
}

void ChunkManager::replace_blocks_in_range(const Vector3 &min_pos, const Vector3 &max_pos, const String &target_block) {
    ChunkOverrideStore::replace_range(
        this,
        indoor_light_controller,
        loaded_chunks,
        persistent_block_overrides,
        chunk_block_data_map,
        min_pos,
        max_pos,
        target_block,
        chunk_size,
        min_height,
        max_height,
        [this](const Vector2i &coord) {
            _request_async_mesh_rebuild(coord);
        }
    );
}

bool ChunkManager::is_block_solid(const Vector3i &block_pos) const {
    return ChunkBlockQuery::is_block_solid(chunk_block_data_map, block_pos, chunk_size, base_y_position);
}

Dictionary ChunkManager::get_current_chunk_block_biomes() {
    Vector3 center_pos = Vector3(0.0f, 0.0f, 0.0f);
    if (Node3D *player = find_local_player()) {
        center_pos = player->get_global_position();
    }
    return ChunkBiomeQuery::get_chunk_block_biomes(center_pos, chunk_size, chunk_biome_data_map);
}

void ChunkManager::_apply_persistent_overrides_to_chunk(const Vector2i &coord) {
    ChunkOverrideStore::apply_overrides_to_chunk(
        coord,
        persistent_block_overrides,
        chunk_block_data_map
    );
}

void ChunkManager::_async_load_task(Variant p_userdata) {
    ChunkAsyncLoadPipeline::run_load_task(this, "_on_chunk_collision_loaded", p_userdata);
}

void ChunkManager::_on_chunk_collision_loaded(Variant p_userdata) {
    ChunkAsyncLoadPipeline::handle_collision_loaded(
        this,
        "_async_build_chunk_mesh",
        loaded_chunks,
        pending_tasks,
        chunk_block_data_map,
        chunk_biome_data_map,
        chunk_size,
        initial_load_started,
        [this](const Vector2i &coord) {
            _mark_skylight_dirty_chunk(coord);
        },
        p_userdata
    );
}

void ChunkManager::_async_build_chunk_mesh(Variant p_userdata) {
    ChunkAsyncLoadPipeline::run_build_mesh_task(this, "_on_chunk_mesh_loaded", p_userdata);
}

void ChunkManager::_on_chunk_mesh_loaded(Variant p_userdata) {
    ChunkAsyncLoadPipeline::handle_mesh_loaded(queue_processor, p_userdata);
}

void ChunkManager::verity_initial_collisions() {
    UtilityFunctions::print("[ChunkManager] Verifying initial collisions on main thread...");
    ChunkVeritier::verity_initial_collisions(chunk_block_data_map);
}

void ChunkManager::set_chunk_size(float p_size) {
    constexpr float FIXED_CHUNK_SIZE = 8.0f;
    (void)p_size;
    chunk_size = FIXED_CHUNK_SIZE;
}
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