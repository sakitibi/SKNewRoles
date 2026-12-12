#include "block_collision_shape.h"
#include <cctype>
#include <cstdint>

using namespace godot;

namespace {
    std::string to_lower_ascii(const std::string &s) {
        std::string out = s;
        for (char &c : out) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return out;
    }

    bool contains_token(const std::string &id, const std::string &token) {
        return id.find(token) != std::string::npos;
    }
}

BlockShapeKind BlockCollisionShape::detect_shape_kind(const std::string &block_id) {
    std::string lower = to_lower_ascii(block_id);

    if (contains_token(lower, "stair")) {
        if (contains_token(lower, "north")) return BlockShapeKind::StairNorth;
        if (contains_token(lower, "south")) return BlockShapeKind::StairSouth;
        if (contains_token(lower, "east"))  return BlockShapeKind::StairEast;
        if (contains_token(lower, "west"))  return BlockShapeKind::StairWest;
        return BlockShapeKind::StairNorth;
    }

    if (contains_token(lower, "slab") || contains_token(lower, "half")) {
        if (contains_token(lower, "top") || contains_token(lower, "upper")) {
            return BlockShapeKind::TopSlab;
        }
        return BlockShapeKind::BottomSlab;
    }

    return BlockShapeKind::FullCube;
}

bool BlockCollisionShape::is_full_occluder(BlockShapeKind kind) {
    return kind == BlockShapeKind::FullCube;
}

std::vector<SubBox> BlockCollisionShape::get_sub_boxes(BlockShapeKind kind) {
    std::vector<SubBox> boxes;

    switch (kind) {
        case BlockShapeKind::BottomSlab: {
            boxes.push_back({ Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.0f, 0.5f) });
            break;
        }
        case BlockShapeKind::TopSlab: {
            boxes.push_back({ Vector3(-0.5f, 0.0f, -0.5f), Vector3(0.5f, 0.5f, 0.5f) });
            break;
        }
        case BlockShapeKind::StairNorth: {
            // 下段全面 + 北(-Z)側の上段ステップ
            boxes.push_back({ Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.0f, 0.5f) });
            boxes.push_back({ Vector3(-0.5f,  0.0f, -0.5f), Vector3(0.5f, 0.5f, 0.0f) });
            break;
        }
        case BlockShapeKind::StairSouth: {
            // 下段全面 + 南(+Z)側の上段ステップ
            boxes.push_back({ Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.0f, 0.5f) });
            boxes.push_back({ Vector3(-0.5f,  0.0f,  0.0f), Vector3(0.5f, 0.5f, 0.5f) });
            break;
        }
        case BlockShapeKind::StairEast: {
            // 下段全面 + 東(+X)側の上段ステップ
            boxes.push_back({ Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.0f, 0.5f) });
            boxes.push_back({ Vector3( 0.0f,  0.0f, -0.5f), Vector3(0.5f, 0.5f, 0.5f) });
            break;
        }
        case BlockShapeKind::StairWest: {
            // 下段全面 + 西(-X)側の上段ステップ
            boxes.push_back({ Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.0f, 0.5f) });
            boxes.push_back({ Vector3(-0.5f,  0.0f, -0.5f), Vector3(0.0f, 0.5f, 0.5f) });
            break;
        }
        case BlockShapeKind::FullCube:
        default: {
            boxes.push_back({ Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.5f, 0.5f) });
            break;
        }
    }

    return boxes;
}

void BlockCollisionShape::append_sub_box_faces(
    const SubBox &box,
    const Vector3 &block_center,
    std::vector<Vector3> &out_faces
) {
    const float x0 = box.min_bound.x;
    const float y0 = box.min_bound.y;
    const float z0 = box.min_bound.z;
    const float x1 = box.max_bound.x;
    const float y1 = box.max_bound.y;
    const float z1 = box.max_bound.z;

    const Vector3 verts[36] = {
        // Top (+Y)
        Vector3(x0, y1, z0), Vector3(x1, y1, z0), Vector3(x1, y1, z1),
        Vector3(x0, y1, z0), Vector3(x1, y1, z1), Vector3(x0, y1, z1),
        // Bottom (-Y)
        Vector3(x0, y0, z1), Vector3(x1, y0, z1), Vector3(x1, y0, z0),
        Vector3(x0, y0, z1), Vector3(x1, y0, z0), Vector3(x0, y0, z0),
        // Front (+Z)
        Vector3(x0, y0, z1), Vector3(x0, y1, z1), Vector3(x1, y1, z1),
        Vector3(x0, y0, z1), Vector3(x1, y1, z1), Vector3(x1, y0, z1),
        // Back (-Z)
        Vector3(x1, y0, z0), Vector3(x1, y1, z0), Vector3(x0, y1, z0),
        Vector3(x1, y0, z0), Vector3(x0, y1, z0), Vector3(x0, y0, z0),
        // Left (-X)
        Vector3(x0, y0, z0), Vector3(x0, y1, z0), Vector3(x0, y1, z1),
        Vector3(x0, y0, z0), Vector3(x0, y1, z1), Vector3(x0, y0, z1),
        // Right (+X)
        Vector3(x1, y0, z1), Vector3(x1, y1, z1), Vector3(x1, y1, z0),
        Vector3(x1, y0, z1), Vector3(x1, y1, z0), Vector3(x1, y0, z0)
    };

    for (uint8_t k = 0; k < 36; ++k) {
        out_faces.push_back(verts[k] + block_center);
    }
}