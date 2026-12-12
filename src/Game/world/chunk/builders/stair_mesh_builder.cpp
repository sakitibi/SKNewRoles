#include "stair_mesh_builder.h"

using namespace godot;

bool StairMeshBuilder::is_stair_shape(BlockShapeKind kind) {
    return kind == BlockShapeKind::StairNorth ||
           kind == BlockShapeKind::StairSouth ||
           kind == BlockShapeKind::StairEast ||
           kind == BlockShapeKind::StairWest;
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
        const Vector2 &u0, const Vector2 &u1, const Vector2 &u2, const Vector2 &u3,
        int mat_slot
    ) {
        StairQuad q;
        q.v[0] = rotate_stair_local(p0, kind);
        q.v[1] = rotate_stair_local(p1, kind);
        q.v[2] = rotate_stair_local(p2, kind);
        q.v[3] = rotate_stair_local(p3, kind);
        q.normal = rotate_stair_dir(n, kind);
        q.uv[0] = u0;
        q.uv[1] = u1;
        q.uv[2] = u2;
        q.uv[3] = u3;
        q.mat_slot = mat_slot;
        out_quads.push_back(q);
    };

    push_quad(
        Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, -0.5f, -0.5f),
        Vector3(0.5f, -0.5f,  0.5f), Vector3(-0.5f, -0.5f, 0.5f),
        Vector3(0.0f, -1.0f, 0.0f),
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f),
        Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
        0
    );

    push_quad(
        Vector3(-0.5f, 0.0f,  0.5f), Vector3(0.0f, 0.0f,  0.5f),
        Vector3(0.0f, 0.0f, -0.5f), Vector3(-0.5f, 0.0f, -0.5f),
        Vector3(0.0f, 1.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(0.5f, 1.0f),
        Vector2(0.5f, 0.0f), Vector2(0.0f, 0.0f),
        1
    );

    push_quad(
        Vector3( 0.5f, -0.5f, -0.5f), Vector3(-0.5f, -0.5f, -0.5f),
        Vector3(-0.5f, 0.0f, -0.5f), Vector3( 0.5f,  0.0f, -0.5f),
        Vector3(0.0f, 0.0f, -1.0f),
        Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
        Vector2(0.0f, 0.5f), Vector2(1.0f, 0.5f),
        2
    );

    push_quad(
        Vector3(-0.5f, -0.5f, 0.5f), Vector3( 0.5f, -0.5f, 0.5f),
        Vector3( 0.5f,  0.0f, 0.5f), Vector3(-0.5f,  0.0f, 0.5f),
        Vector3(0.0f, 0.0f, 1.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.5f), Vector2(0.0f, 0.5f),
        2
    );

    push_quad(
        Vector3(-0.5f, -0.5f, -0.5f), Vector3(-0.5f, -0.5f,  0.5f),
        Vector3(-0.5f,  0.0f,  0.5f), Vector3(-0.5f,  0.0f, -0.5f),
        Vector3(-1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.5f), Vector2(0.0f, 0.5f),
        2
    );

    push_quad(
        Vector3(0.5f, -0.5f,  0.5f), Vector3(0.5f, -0.5f, -0.5f),
        Vector3(0.5f,  0.0f, -0.5f), Vector3(0.5f,  0.0f,  0.5f),
        Vector3(1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.5f), Vector2(0.0f, 0.5f),
        2
    );

    push_quad(
        Vector3(0.0f, 0.5f,  0.5f), Vector3(0.5f, 0.5f,  0.5f),
        Vector3(0.5f, 0.5f, -0.5f), Vector3(0.0f, 0.5f, -0.5f),
        Vector3(0.0f, 1.0f, 0.0f),
        Vector2(0.5f, 1.0f), Vector2(1.0f, 1.0f),
        Vector2(1.0f, 0.0f), Vector2(0.5f, 0.0f),
        3
    );

    push_quad(
        Vector3(0.5f, 0.0f, -0.5f), Vector3(0.0f, 0.0f, -0.5f),
        Vector3(0.0f, 0.5f, -0.5f), Vector3(0.5f, 0.5f, -0.5f),
        Vector3(0.0f, 0.0f, -1.0f),
        Vector2(0.5f, 0.5f), Vector2(0.0f, 0.5f),
        Vector2(0.0f, 0.0f), Vector2(0.5f, 0.0f),
        4
    );

    push_quad(
        Vector3(0.0f, 0.0f, 0.5f), Vector3(0.5f, 0.0f, 0.5f),
        Vector3(0.5f, 0.5f, 0.5f), Vector3(0.0f, 0.5f, 0.5f),
        Vector3(0.0f, 0.0f, 1.0f),
        Vector2(0.5f, 0.5f), Vector2(1.0f, 0.5f),
        Vector2(1.0f, 0.0f), Vector2(0.5f, 0.0f),
        5
    );

    push_quad(
        Vector3(0.0f, 0.0f, -0.5f), Vector3(0.0f, 0.0f,  0.5f),
        Vector3(0.0f, 0.5f,  0.5f), Vector3(0.0f, 0.5f, -0.5f),
        Vector3(-1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 0.5f), Vector2(1.0f, 0.5f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        6
    );

    push_quad(
        Vector3(0.5f, 0.0f,  0.5f), Vector3(0.5f, 0.0f, -0.5f),
        Vector3(0.5f, 0.5f, -0.5f), Vector3(0.5f, 0.5f,  0.5f),
        Vector3(1.0f, 0.0f, 0.0f),
        Vector2(0.0f, 0.5f), Vector2(1.0f, 0.5f),
        Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f),
        6
    );
}