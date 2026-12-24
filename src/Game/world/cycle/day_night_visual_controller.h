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

            // 夜の空・ライト・環境光色
            Color _night_sky_top = Color(0.02f, 0.035f, 0.09f, 1.0f);
            Color _night_sky_horizon = Color(0.05f, 0.08f, 0.18f, 1.0f);
            Color _night_light_color = Color(0.24f, 0.34f, 0.65f, 1.0f);
            float _night_light_energy = 0.11f;

            float _day_ambient_energy = 0.45f;
            float _night_ambient_energy = 0.14f;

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