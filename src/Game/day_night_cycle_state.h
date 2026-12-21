#pragma once

namespace godot {
    class DayNightCycleState {
        public:
            enum Phase {
                PHASE_DAY = 0,
                PHASE_NIGHT = 1
            };

            struct StepResult {
                bool day_changed = false;
                bool phase_changed = false;
            };

        private:
            int _day = 1;
            int _phase = PHASE_DAY;
            double _elapsed = 0.0;
            bool _paused = false;

            // デフォルト時間（秒）
            double _first_day_duration = 60.0;
            double _night_duration = 90.0;
            double _day_duration = 180.0;

            void _advance_phase(StepResult &out_result);

        public:
            StepResult update(double delta);
            StepResult reset(int start_day = 1, int start_phase = PHASE_DAY, double elapsed = 0.0);

            void set_day(int day);
            int get_day() const;

            bool set_phase(int phase);
            int get_phase() const;

            void set_elapsed(double elapsed);
            double get_elapsed() const;

            void set_paused(bool paused);
            bool is_paused() const;

            void set_first_day_duration(double seconds);
            double get_first_day_duration() const;

            void set_night_duration(double seconds);
            double get_night_duration() const;

            void set_day_duration(double seconds);
            double get_day_duration() const;

            double get_phase_duration() const;
            double get_phase_progress() const;
            double get_remaining_time() const;
    };
}