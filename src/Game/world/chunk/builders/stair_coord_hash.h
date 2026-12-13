#pragma once

#include <cstddef>
#include <functional>
#include <godot_cpp/variant/vector3i.hpp>

namespace godot {
    struct LocalStairCoordHash {
        std::size_t operator()(const Vector3i &v) const {
            std::size_t h1 = std::hash<int>()(v.x);
            std::size_t h2 = std::hash<int>()(v.y);
            std::size_t h3 = std::hash<int>()(v.z);
            return h1 ^ (h2 << 1) ^ (h3 << 2);
        }
    };
}