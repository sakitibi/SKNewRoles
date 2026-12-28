#pragma once

#include <vector>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include "../../collision/block_collision_shape.h"

namespace godot {
    struct StairQuad {
        Vector3 v[4];
        Vector3 normal;
        Vector2 uv[4];
        int mat_slot;
    };

    class StairMeshBuilder {
        public:
            static bool is_stair_shape(BlockShapeKind kind);
            static Vector3 rotate_stair_local(const Vector3 &p, BlockShapeKind kind);
            static Vector3 rotate_stair_dir(const Vector3 &n, BlockShapeKind kind);
            static void build_stair_quads(BlockShapeKind kind, std::vector<StairQuad> &out_quads);
    };
}