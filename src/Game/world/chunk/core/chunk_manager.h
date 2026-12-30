#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/character_body3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include "../queue/chunk_queue_processor.h"
#include "../lighting/chunk_light_sync.h"
#include "../mesh/chunk_async_mesh_coordinator.h"
#include "../query/chunk_block_query.h"
#include "../edit/chunk_override_store.h"
#include "../loader/chunk_loader.h"
#include "../loader/chunk_async_load_pipeline.h"
#include "../queue/chunk_build_queue.h"
#include "../builders/mesh/chunk_mesh_worker_runner.h"

namespace godot {
    class ChunkManager : public Node3D {
        GDCLASS(ChunkManager, Node3D)

        private:
            float chunk_size = 16.0f;
            int render_distance = 2;

            float chunk_height = 0.0f;
            float base_y_position = 0.0f;

            float min_height = -64.0f;
            float max_height = 320.0f;

            bool initial_load_started = false;
            bool initial_load_complete = false;
            uint32_t max_pending_chunk_tasks = 8;
            bool first_update = true;
            float chunk_update_timer = 0.0f;
            NodePath player_path;
            Node *indoor_light_controller = nullptr;

            uint64_t player_instance_id = 0;
            Vector2i current_chunk_coord = Vector2i(-999999, -999999);

            HashMap<Vector2i, Node3D *> loaded_chunks;
            HashMap<Vector2i, int64_t> pending_tasks;
            HashMap<Vector2i, HashMap<String, Vector<Vector3>>> chunk_block_data_map;

            HashMap<Vector2i, HashMap<Vector3, String>> chunk_biome_data_map;

            ChunkQueueProcessor queue_processor;
            ChunkBuildQueue mesh_build_queue_;
            ChunkMeshWorkerRunner mesh_worker_runner_{mesh_build_queue_};
            std::vector<ChunkBuildResult> drained_worker_results_;

            String region_folder_path = "user://game_asset/regions/";
            std::shared_ptr<SharedWorldStairSet> world_stair_blocks =
                std::make_shared<SharedWorldStairSet>();
            std::shared_ptr<std::mutex> stair_mutex =
                std::make_shared<std::mutex>();

            HashMap<Vector2i, HashMap<Vector3, String>> persistent_block_overrides;

            Node3D *find_local_player();
            void _safe_preload_block_meshes();
            void _check_and_complete_initial_load();
            void _sync_indoor_light_controller();
            void _rebuild_indoor_skylight();
            void _rebuild_loaded_chunk_meshes();
            void _rebuild_adjacent_loaded_meshes(const std::vector<Vector2i> &coords);
            void _mark_skylight_dirty_chunk(const Vector2i &coord);
            void _flush_indoor_skylight(bool force_full_rebuild = false);
            void _request_async_mesh_rebuild(const Vector2i &coord);
            void _apply_persistent_overrides_to_chunk(const Vector2i &coord);
            void _drain_worker_mesh_results();

        protected:
            static void _bind_methods();

        public:
            ChunkManager();
            ~ChunkManager();

            void _ready() override;
            void _process(double delta) override;
            void _exit_tree() override;

            void _async_load_task(Variant p_userdata);
            void _on_chunk_collision_loaded(Variant p_userdata);
            void _async_build_chunk_mesh(Variant p_userdata);
            void _on_chunk_mesh_loaded(Variant p_userdata);
            void _async_rebuild_adjacent_mesh(Variant p_userdata);
            void _on_adjacent_mesh_rebuilt(Variant p_userdata);

            void spawn_falling_block(const Vector3 &spawn_pos, const String &block_type = "stone");
            void _on_block_landed(const Vector3 &land_pos, const String &block_type);

            void verity_initial_collisions();

            ChunkBuildQueue &get_mesh_build_queue() { return mesh_build_queue_; }
            HashMap<Vector2i, Node3D *> &get_loaded_chunks() { return loaded_chunks; }
            HashMap<Vector2i, int64_t> &get_pending_tasks() { return pending_tasks; }
            uint32_t get_max_pending_chunk_tasks() const { return max_pending_chunk_tasks; }
            std::shared_ptr<SharedWorldStairSet> get_world_stair_blocks() { return world_stair_blocks; }
            std::shared_ptr<std::mutex> get_stair_mutex() { return stair_mutex; }
            HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &get_chunk_block_data_map() { return chunk_block_data_map; }
            HashMap<Vector2i, HashMap<Vector3, String>> &get_chunk_biome_data_map() { return chunk_biome_data_map; }

            Dictionary get_current_chunk_block_biomes();
            void replace_blocks_in_range(const Vector3 &min_pos, const Vector3 &max_pos, const String &target_block = "stone");

            void unload_chunk(const Vector2i &coord);

            bool has_block_at(const Vector3i &block_pos) const;
            bool is_block_solid(const Vector3i &block_pos) const;

            void set_indoor_light_controller(Node *p_controller);
            Node *get_indoor_light_controller() const;

            void set_chunk_size(float p_size);
            float get_chunk_size() const;

            bool is_initial_load_complete() const;
            void set_initial_load_complete(bool complete);

            void set_render_distance(int p_dist);
            int get_render_distance() const;

            void set_chunk_height(float p_height);
            float get_chunk_height() const;

            void set_base_y_position(float p_y);
            float get_base_y_position() const;

            void set_min_height(float p_height);
            float get_min_height() const;

            void set_max_height(float p_height);
            float get_max_height() const;

            void set_player_path(const NodePath &p_path);
            NodePath get_player_path() const;

            void set_region_folder_path(const String &p_path);
            String get_region_folder_path() const;
    };
}