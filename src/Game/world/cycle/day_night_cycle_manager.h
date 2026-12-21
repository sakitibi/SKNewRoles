#pragma once

#include "day_night_cycle_state.h"
#include "day_night_visual_controller.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/node_path.hpp>

namespace godot {
    class DayNightCycleManager : public Node {
        GDCLASS(DayNightCycleManager, Node);
        public:
            enum Phase {
                PHASE_DAY = DayNightCycleState::PHASE_DAY,
                PHASE_NIGHT = DayNightCycleState::PHASE_NIGHT
            };

        private:
            DayNightCycleState _state;
            DayNightVisualController _visuals;

            void _emit_step_events(const DayNightCycleState::StepResult &step);
            void _sync_visuals();

        protected:
            static void _bind_methods();
            void _notification(int p_what);

        public:
            DayNightCycleManager();
            ~DayNightCycleManager() override = default;

            void _process(double delta) override;

            void set_day(int p_day);
            int get_day() const;

            void set_phase(int p_phase);
            int get_phase() const;

            void set_elapsed(double p_elapsed);
            double get_elapsed() const;

            double get_phase_duration() const;
            double get_phase_progress() const;
            double get_remaining_time() const;

            void set_paused(bool p_paused);
            bool is_paused() const;

            void set_first_day_duration(double p_seconds);
            double get_first_day_duration() const;

            void set_night_duration(double p_seconds);
            double get_night_duration() const;

            void set_day_duration(double p_seconds);
            double get_day_duration() const;

            void set_world_environment_path(const NodePath &p_path);
            NodePath get_world_environment_path() const;

            void set_directional_light_path(const NodePath &p_path);
            NodePath get_directional_light_path() const;

            void reset_cycle(int p_start_day = 1, int p_start_phase = PHASE_DAY, double p_elapsed = 0.0);
    };
}

VARIANT_ENUM_CAST(godot::DayNightCycleManager::Phase);