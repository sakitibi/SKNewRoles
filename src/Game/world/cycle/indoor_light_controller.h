#pragma once

#include "skylight_grid.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
    class IndoorLightController : public Node {
        GDCLASS(IndoorLightController, Node);

        private:
            SkylightGrid _grid;
            NodePath _chunk_manager_path;
            NodePath _day_night_manager_path;
            float _voxel_size = 1.0f;
            float _night_ambient_factor = 0.15f;

            bool _is_block_opaque(const Vector3i &block_pos) const;
            float _get_time_of_day_factor() const;
            Vector3i _world_to_block(const Vector3 &world_pos) const;

        protected:
            static void _bind_methods();

        public:
            void set_chunk_manager_path(const NodePath &path);
            NodePath get_chunk_manager_path() const;

            void set_day_night_manager_path(const NodePath &path);
            NodePath get_day_night_manager_path() const;

            void set_voxel_size(float size);
            float get_voxel_size() const;

            void set_decay_per_step(int decay);
            int get_decay_per_step() const;

            void set_night_ambient_factor(float factor);
            float get_night_ambient_factor() const;

            void set_bounds(const Vector3i &min_bound, const Vector3i &max_bound);
            void rebuild_skylight();

            // 0〜15 の段階（整数）を取得
            int get_light_level_at_block_pos(const Vector3i &block_pos) const;
            int get_light_level_at_world_pos(const Vector3 &world_pos) const;

            // 0.0〜1.0 の明るさ率を取得
            float get_light_at_block_pos(const Vector3i &block_pos) const;
            float get_light_at_world_pos(const Vector3 &world_pos) const;

            // 指定ノードに明るさ色を適用するヘルパー
            void apply_tint_to_node(Node *target, const Vector3 &world_pos, const Color &base_color = Color(1, 1, 1, 1)) const;
        };
}