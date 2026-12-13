#include "stair_mesh_builder.h"
#include <utility>

using namespace godot;

bool StairMeshBuilder::is_stair_shape(BlockShapeKind kind) {
    return kind == BlockShapeKind::StairNorth ||
           kind == BlockShapeKind::StairSouth ||
           kind == BlockShapeKind::StairEast ||
           kind == BlockShapeKind::StairWest ||
           kind == BlockShapeKind::TopStairNorth ||
           kind == BlockShapeKind::TopStairSouth ||
           kind == BlockShapeKind::TopStairEast ||
           kind == BlockShapeKind::TopStairWest;
}

Vector3 StairMeshBuilder::rotate_stair_local(const Vector3 &p, BlockShapeKind kind) {
    switch (kind) {
        case BlockShapeKind::StairEast:
            return p;
        case BlockShapeKind::StairWest:
            return Vector3(-p.x, p.y, -p.z);
        case BlockShapeKind::StairNorth:
            return Vector3(p.z, p.y, -p.x);
        case BlockShapeKind::StairSouth:
            return Vector3(-p.z, p.y, p.x);

        case BlockShapeKind::TopStairEast:
            return Vector3(p.x, -p.y, p.z);
        case BlockShapeKind::TopStairWest:
            return Vector3(-p.x, -p.y, -p.z);
        case BlockShapeKind::TopStairNorth:
            return Vector3(p.z, -p.y, -p.x);
        case BlockShapeKind::TopStairSouth:
            return Vector3(-p.z, -p.y, p.x);
        default:
            return p;
    }
}

Vector3 StairMeshBuilder::rotate_stair_dir(const Vector3 &n, BlockShapeKind kind) {
    Vector3 r = rotate_stair_local(n, kind);
    return r.normalized();
}

void StairMeshBuilder::build_stair_quads(BlockShapeKind kind, std::vector<StairQuad> &out_quads) {
    out_quads.clear();
    out_quads.reserve(11);

    auto push_quad = [&](
        const Vector3 &p0, const Vector3 &p1, const Vector3 &p2, const Vector3 &p3,
        const Vector3 &n,
        Vector2 u0, Vector2 u1, Vector2 u2, Vector2 u3,
        int mat_slot
    ) {
        Vector3 rv0 = rotate_stair_local(p0, kind);
        Vector3 rv1 = rotate_stair_local(p1, kind);
        Vector3 rv2 = rotate_stair_local(p2, kind);
        Vector3 rv3 = rotate_stair_local(p3, kind);
        Vector3 desired_n = rotate_stair_dir(n, kind);

        Vector3 cross_v = (rv1 - rv0).cross(rv2 - rv0);
        if (cross_v.length_squared() > 1e-8f && cross_v.dot(desired_n) > 0.0f) {
            std::swap(rv1, rv3);
            std::swap(u1, u3);
            cross_v = (rv1 - rv0).cross(rv2 - rv0);
        }

        Vector3 rn = (cross_v.length_squared() > 1e-8f) ? (-cross_v).normalized() : desired_n;

        StairQuad q;
        q.v[0] = rv0;
        q.v[1] = rv1;
        q.v[2] = rv2;
        q.v[3] = rv3;
        q.normal = rn;
        q.uv[0] = u0;
        q.uv[1] = u1;
        q.uv[2] = u2;
        q.uv[3] = u3;
        q.mat_slot = mat_slot;
        out_quads.push_back(q);
    };

    // 1. BaseDown (-Y) -> QuadMesh_1x1, mat_slot 0
    push_quad(
        Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, -0.5f, -0.5f),
        Vector3(0.5f, -0.5f,  0.5f), Vector3(-0.5f, -0.5f, 0.5f),
        Vector3(0.0f, -1.0f, 0.0f),
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f),
        Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
        0
    );

    // 2. BaseUpLeft (+Y) -> QuadMesh_1x05 (rotated), mat_slot 1 (uv1_scale: 1, 0.5 / offset: 0, 0.5)
    push_quad(
        Vector3(-0.5f, 0.0f,  0.5f), Vector3(0.0f, 0.0f,  0.5f),
        Vector3(0.0f, 0.0f, -0.5f), Vector3(-0.5f, 0.0f, -0.5f),
        Vector3(0.0f, 1.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(0.0f, 0.0f),
        Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f),
        1
    );

    // 3. BaseNorth (-Z) -> mat_slot 2
    push_quad(
        Vector3( 0.5f, -0.5f, -0.5f), Vector3(-0.5f, -0.5f, -0.5f),
        Vector3(-0.5f,  0.0f, -0.5f), Vector3( 0.5f,  0.0f, -0.5f),
        Vector3(0.0f, 0.0f, -1.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        2
    );

    // 4. BaseSouth (+Z) -> mat_slot 2
    push_quad(
        Vector3(-0.5f, -0.5f, 0.5f), Vector3( 0.5f, -0.5f, 0.5f),
        Vector3( 0.5f,  0.0f, 0.5f), Vector3(-0.5f,  0.0f, 0.5f),
        Vector3(0.0f, 0.0f, 1.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        2
    );

    // 5. BaseWest (-X) -> mat_slot 2
    push_quad(
        Vector3(-0.5f, -0.5f, -0.5f), Vector3(-0.5f, -0.5f,  0.5f),
        Vector3(-0.5f,  0.0f,  0.5f), Vector3(-0.5f,  0.0f, -0.5f),
        Vector3(-1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        2
    );

    // 6. BaseEast (+X) -> mat_slot 2
    push_quad(
        Vector3(0.5f, -0.5f,  0.5f), Vector3(0.5f, -0.5f, -0.5f),
        Vector3(0.5f,  0.0f, -0.5f), Vector3(0.5f,  0.0f,  0.5f),
        Vector3(1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        2
    );

    // 7. StepUp (+Y) -> QuadMesh_05x1 (rotated), mat_slot 3 (uv1_scale: 1, 0.5 / offset: 0.5, 0.5)
    push_quad(
        Vector3(0.0f, 0.5f,  0.5f), Vector3(0.5f, 0.5f,  0.5f),
        Vector3(0.5f, 0.5f, -0.5f), Vector3(0.0f, 0.5f, -0.5f),
        Vector3(0.0f, 1.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(0.0f, 0.0f),
        Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f),
        3
    );

    // 8. StepNorth (-Z) -> mat_slot 4 (uv1_scale: 0.5, 0.5 / offset: 0, 0)
    push_quad(
        Vector3(0.5f, 0.0f, -0.5f), Vector3(0.0f, 0.0f, -0.5f),
        Vector3(0.0f, 0.5f, -0.5f), Vector3(0.5f, 0.5f, -0.5f),
        Vector3(0.0f, 0.0f, -1.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        4
    );

    // 9. StepSouth (+Z) -> mat_slot 5 (uv1_scale: 0.5, 0.5 / offset: 0.5, 0)
    push_quad(
        Vector3(0.0f, 0.0f, 0.5f), Vector3(0.5f, 0.0f, 0.5f),
        Vector3(0.5f, 0.5f, 0.5f), Vector3(0.0f, 0.5f, 0.5f),
        Vector3(0.0f, 0.0f, 1.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        5
    );

    // 10. StepWestRiser (-X) -> mat_slot 6 (uv1_scale: 1, 0.5 / offset: 0, 0)
    push_quad(
        Vector3(0.0f, 0.0f, -0.5f), Vector3(0.0f, 0.0f,  0.5f),
        Vector3(0.0f, 0.5f,  0.5f), Vector3(0.0f, 0.5f, -0.5f),
        Vector3(-1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        6
    );

    // 11. StepEast (+X) -> mat_slot 6
    push_quad(
        Vector3(0.5f, 0.0f,  0.5f), Vector3(0.5f, 0.0f, -0.5f),
        Vector3(0.5f, 0.5f, -0.5f), Vector3(0.5f, 0.5f,  0.5f),
        Vector3(1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        6
    );
}