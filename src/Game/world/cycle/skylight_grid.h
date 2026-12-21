#pragma once

#include <functional>
#include <godot_cpp/variant/vector3i.hpp>
#include <unordered_map>

namespace godot {
    struct Vec3iHash {
        std::size_t operator()(const Vector3i &v) const noexcept {
            std::size_t h1 = std::hash<int>{}(v.x);
            std::size_t h2 = std::hash<int>{}(v.y);
            std::size_t h3 = std::hash<int>{}(v.z);
            return h1 ^ (h2 * 0x9e3779b9u + (h1 << 6) + (h1 >> 2)) ^
                (h3 * 0x85ebca6bu + (h2 << 4) + (h2 >> 2));
        }
    };

    class SkylightGrid {
        public:
            static constexpr int MIN_LIGHT_LEVEL = 0;
            static constexpr int MAX_LIGHT_LEVEL = 15;

            using IsOpaqueFn = std::function<bool(const Vector3i &pos)>;

        private:
            int _min_x = -32;
            int _max_x = 32;
            int _min_y = -16;
            int _max_y = 64;
            int _min_z = -32;
            int _max_z = 32;
            int _decay_per_step = 1;

            std::unordered_map<Vector3i, int, Vec3iHash> _light_levels;

            bool _in_bounds(const Vector3i &p) const;

        public:
            void set_bounds(const Vector3i &min_bound, const Vector3i &max_bound);
            void set_decay_per_step(int decay);
            int get_decay_per_step() const;

            void recompute(const IsOpaqueFn &is_opaque);

            int get_skylight_level(const Vector3i &pos) const;

            float get_skylight_normalized(const Vector3i &pos) const;
    };
}