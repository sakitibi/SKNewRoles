#include "stair_surface_emitter.h"
#include "stair_mesh_builder.h"
#include "../surfaces/surface_quad_appender.h"
#include "../surfaces/native_surface_layout.h"
#include "../../mesh/mesh_process_timer.h"

using namespace godot;

namespace {
    inline Color sample_stair_color(
        const SkylightGrid *skylight_grid,
        const Vector3i &sample_pos,
        const Vector3i &chunk_origin,
        int chunk_size,
        uint8_t loaded_neighbor_mask,
        float min_brightness = 0.05f
    ) {
        if (!skylight_grid) {
            return Color(1.0f, 1.0f, 1.0f, 1.0f);
        }
        float sky_norm = skylight_grid->get_skylight_normalized(sample_pos);
        if (!skylight_grid->contains(sample_pos)) {
            const bool known_neighbor_air =
                ((sample_pos.x < chunk_origin.x) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_WEST)) ||
                ((sample_pos.x >= chunk_origin.x + chunk_size) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_EAST)) ||
                ((sample_pos.z < chunk_origin.z) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_NORTH)) ||
                ((sample_pos.z >= chunk_origin.z + chunk_size) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_SOUTH));
            if (known_neighbor_air && sample_pos.y >= -64 && sample_pos.y <= 320) {
                sky_norm = 1.0f;
            }
        }
        const float brightness = native_lighting::compute_face_brightness(sky_norm, min_brightness);
        return Color(brightness, brightness, brightness, 1.0f);
    }
}

void StairSurfaceEmitter::emit_surfaces(
    std::unordered_map<Material*, PureSurfaceData> &surface_map,
    const BlockMeshData &mesh_data,
    BlockShapeKind shape_kind,
    const std::vector<Vector3> &positions,
    const Vector3i &chunk_origin,
    const SkylightGrid *skylight_grid,
    int chunk_size,
    uint8_t loaded_neighbor_mask
) {
    MeshProcessTimer timer("[StairSurfaceEmitter] emit_surfaces");
    if (positions.empty()) {
        return;
    }

    std::vector<StairQuad> stair_quads;
    StairMeshBuilder::build_stair_quads(shape_kind, stair_quads);
    const size_t estimated_faces = positions.size() * stair_quads.size();

    for (const Vector3 &pos : positions) {
        native_lighting::NativeGridPos n_grid = native_lighting::to_grid_pos(pos.x, pos.y, pos.z);
        n_grid.x += chunk_origin.x;
        n_grid.z += chunk_origin.z;
        const Vector3i grid_pos(n_grid.x, n_grid.y, n_grid.z);

        const Vector3 block_center(pos.x + 0.5f, pos.y + 0.5f, pos.z + 0.5f);
        for (const StairQuad &q : stair_quads) {
            const Vector3 world_v[4] = {
                block_center + q.v[0],
                block_center + q.v[1],
                block_center + q.v[2],
                block_center + q.v[3]
            };
            const native_lighting::NativeGridPos n_dir = native_lighting::to_grid_pos(q.normal.x, q.normal.y, q.normal.z);
            const Vector3i normal_dir(n_dir.x, n_dir.y, n_dir.z);
            const Color c = sample_stair_color(
                skylight_grid,
                grid_pos + normal_dir,
                chunk_origin,
                chunk_size,
                loaded_neighbor_mask,
                0.05f
            );
            const Color face_colors[4] = {c, c, c, c};

            SurfaceQuadAppender::append_quad(
                surface_map,
                mesh_data,
                q.mat_slot,
                world_v,
                q.normal,
                q.uv,
                face_colors,
                estimated_faces
            );
        }
    }
}