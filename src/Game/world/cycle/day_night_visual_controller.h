#pragma once

#include "day_night_cycle_state.h"

#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/node_path.hpp>

namespace godot {
    class DayNightVisualController {
        private:
            NodePath _world_environment_path;
            NodePath _directional_light_path;

            // 昼の空・ライト色
            Color _day_sky_top = Color(0.28f, 0.55f, 0.92f, 1.0f);
            Color _day_sky_horizon = Color(0.68f, 0.84f, 0.98f, 1.0f);
            Color _day_light_color = Color(1.0f, 0.96f, 0.88f, 1.0f);
            float _day_light_energy = 1.15f;

            // 夜の空・ライト色
            Color _night_sky_top = Color(0.03f, 0.05f, 0.13f, 1.0f);
            Color _night_sky_horizon = Color(0.08f, 0.12f, 0.24f, 1.0f);
            Color _night_light_color = Color(0.35f, 0.48f, 0.82f, 1.0f);
            float _night_light_energy = 0.20f;

            WorldEnvironment *_resolve_world_environment(const Node *owner) const;
            DirectionalLight3D *_resolve_directional_light(const Node *owner) const;

        public:
            void set_world_environment_path(const NodePath &path);
            NodePath get_world_environment_path() const;

            void set_directional_light_path(const NodePath &path);
            NodePath get_directional_light_path() const;

            void apply(const Node *owner, const DayNightCycleState &state) const;
    };
}