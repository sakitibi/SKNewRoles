#pragma once

#include <godot_cpp/variant/vector3.hpp>
#include <string>
#include <vector>

namespace godot {
    enum class BlockShapeKind {
        FullCube,
        BottomSlab,
        TopSlab,
        StairNorth,
        StairSouth,
        StairEast,
        StairWest,
        TopStairNorth,
        TopStairSouth,
        TopStairEast,
        TopStairWest
    };

    struct SubBox {
        Vector3 min_bound;
        Vector3 max_bound;
    };

    class BlockCollisionShape {
        public:
            static BlockShapeKind detect_shape_kind(const std::string &block_id);
            static bool is_full_occluder(BlockShapeKind kind);
            static std::vector<SubBox> get_sub_boxes(BlockShapeKind kind);
            static void append_sub_box_faces(
                const SubBox &box,
                const Vector3 &block_center,
                std::vector<Vector3> &out_faces
            );
    };
}