#include "greedy_slice_collector.h"
#include "surface_quad_appender.h"
#include "native_surface_layout.h"
#include "native_greedy_mesher.h"
#include "../../cube_mesh_utils.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>

using namespace godot;

namespace {
    inline native_lighting::NativeGridPos to_native_grid(const Vector3i &v) {
        return native_lighting::NativeGridPos{v.x, v.y, v.z};
    }

    inline native_lighting::NativeVec3 to_native_vec3(const Vector3 &v) {
        return native_lighting::NativeVec3{v.x, v.y, v.z};
    }

    inline native_lighting::NativeVec2 to_native_vec2(const Vector2 &v) {
        return native_lighting::NativeVec2{v.x, v.y};
    }

    inline Vector3 to_godot_vec3(const native_lighting::NativeVec3 &v) {
        return Vector3(v.x, v.y, v.z);
    }

    inline Vector2 to_godot_vec2(const native_lighting::NativeVec2 &v) {
        return Vector2(v.x, v.y);
    }

    template <typename HashT>
    std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash>
    to_native_pos_set(const std::unordered_set<Vector3i, HashT> &src) {
        std::unordered_set<native_lighting::NativeGridPos, native_lighting::NativeGridPosHash> dst;
        dst.reserve(src.size());
        for (const Vector3i &p : src) {
            dst.insert(native_lighting::NativeGridPos{p.x, p.y, p.z});
        }
        return dst;
    }

    inline float sample_face_brightness(
        const SkylightGrid *skylight_grid,
        const Vector3i &sample_pos,
        const Vector3i &chunk_origin,
        int chunk_size,
        uint8_t loaded_neighbor_mask,
        float min_brightness = 0.15f
    ) {
        if (!skylight_grid) {
            return 1.0f;
        }
        if (!skylight_grid->contains(sample_pos)) {
            const bool known_neighbor_air =
                ((sample_pos.x < chunk_origin.x) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_WEST)) ||
                ((sample_pos.x >= chunk_origin.x + chunk_size) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_EAST)) ||
                ((sample_pos.z < chunk_origin.z) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_NORTH)) ||
                ((sample_pos.z >= chunk_origin.z + chunk_size) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_SOUTH));
            if (known_neighbor_air && sample_pos.y >= -64 && sample_pos.y <= 320) {
                return native_lighting::compute_face_brightness(1.0f, min_brightness);
            }
        }
        const float sky_norm = skylight_grid->get_skylight_normalized(sample_pos);
        return native_lighting::compute_face_brightness(sky_norm, min_brightness);
    }

    struct SliceKey {
        int face_index = 0;
        int slice = 0;

        bool operator<(const SliceKey &o) const noexcept {
            if (face_index != o.face_index) {
                return face_index < o.face_index;
            }
            return slice < o.slice;
        }
    };

    struct PlacedFace {
        Vector3 base_pos;
        Vector3i grid_pos;
        int u = 0;
        int v = 0;
        native_lighting::FaceCellSample sample;
    };

    struct SliceBucket {
        int u_min = 0;
        int u_max = 0;
        int v_min = 0;
        int v_max = 0;
        std::vector<PlacedFace> entries;
    };
}

template <typename HashT>
void GreedySliceCollector::emit_surfaces(
    std::unordered_map<Material*, PureSurfaceData> &surface_map,
    const BlockMeshData &mesh_data,
    const std::vector<Vector3> &positions,
    const Vector3i &chunk_origin,
    float height,
    const std::unordered_set<Vector3i, HashT> &occupied_blocks,
    const std::unordered_set<Vector3i, HashT> &dirt_path_blocks,
    const std::unordered_set<Vector3i, HashT> &stair_blocks,
    const SkylightGrid *skylight_grid,
    int chunk_size,
    uint8_t loaded_neighbor_mask
) {
    Vector<CubeFaceData> cube_faces = CubeMeshUtils::get_cube_faces(height);
    auto native_occupied = to_native_pos_set(occupied_blocks);
    auto native_dirt_paths = to_native_pos_set(dirt_path_blocks);
    auto native_stairs = to_native_pos_set(stair_blocks);

    std::map<SliceKey, SliceBucket> buckets;

    for (const Vector3 &pos : positions) {
        native_lighting::NativeGridPos n_grid = native_lighting::to_grid_pos(pos.x, pos.y, pos.z);
        n_grid.x += chunk_origin.x;
        n_grid.z += chunk_origin.z;
        const Vector3i grid_pos(n_grid.x, n_grid.y, n_grid.z);

        for (int f = 0; f < 6; ++f) {
            const CubeFaceData &face = cube_faces[f];
            const Vector3i neighbor_pos = grid_pos + face.dir;

            if (native_lighting::is_neighbor_occluding(
                to_native_grid(neighbor_pos),
                native_occupied,
                native_dirt_paths,
                native_stairs
            )) {
                continue;
            }

            int slice = 0;
            int u = 0;
            int v = 0;
            if (std::abs(face.dir.x) > 0) {
                slice = grid_pos.x;
                u = grid_pos.z;
                v = grid_pos.y;
            } else if (std::abs(face.dir.y) > 0) {
                slice = grid_pos.y;
                u = grid_pos.x;
                v = grid_pos.z;
            } else {
                slice = grid_pos.z;
                u = grid_pos.x;
                v = grid_pos.y;
            }

            const float brightness = sample_face_brightness(
                skylight_grid,
                neighbor_pos,
                chunk_origin,
                chunk_size,
                loaded_neighbor_mask
            );
            SliceKey key{f, slice};
            SliceBucket &bucket = buckets[key];
            if (bucket.entries.empty()) {
                bucket.u_min = bucket.u_max = u;
                bucket.v_min = bucket.v_max = v;
            } else {
                bucket.u_min = std::min(bucket.u_min, u);
                bucket.u_max = std::max(bucket.u_max, u);
                bucket.v_min = std::min(bucket.v_min, v);
                bucket.v_max = std::max(bucket.v_max, v);
            }

            bucket.entries.push_back(PlacedFace{
                pos,
                grid_pos,
                u,
                v,
                native_lighting::FaceCellSample{true, f, brightness}
            });
        }
    }

    const size_t estimated_faces = std::max<size_t>(1, positions.size());

    for (const auto &kv : buckets) {
        const SliceKey &key = kv.first;
        const SliceBucket &bucket = kv.second;
        const CubeFaceData &face = cube_faces[key.face_index];

        const int nu = bucket.u_max - bucket.u_min + 1;
        const int nv = bucket.v_max - bucket.v_min + 1;
        if (nu <= 0 || nv <= 0) {
            continue;
        }

        std::vector<native_lighting::FaceCellSample> grid_cells(
            static_cast<size_t>(nu * nv),
            native_lighting::FaceCellSample{false, key.face_index, 1.0f}
        );
        std::unordered_map<size_t, Vector3> cell_base_pos;
        cell_base_pos.reserve(bucket.entries.size());

        for (const PlacedFace &pf : bucket.entries) {
            const int lu = pf.u - bucket.u_min;
            const int lv = pf.v - bucket.v_min;
            const size_t idx = static_cast<size_t>(lv * nu + lu);
            grid_cells[idx] = pf.sample;
            cell_base_pos[idx] = pf.base_pos;
        }

        native_lighting::NativeVec3 axis_u{0.0f, 0.0f, 0.0f};
        native_lighting::NativeVec3 axis_v{0.0f, 0.0f, 0.0f};
        if (std::abs(face.dir.x) > 0) {
            axis_u = native_lighting::NativeVec3{0.0f, 0.0f, 1.0f};
            axis_v = native_lighting::NativeVec3{0.0f, 1.0f, 0.0f};
        } else if (std::abs(face.dir.y) > 0) {
            axis_u = native_lighting::NativeVec3{1.0f, 0.0f, 0.0f};
            axis_v = native_lighting::NativeVec3{0.0f, 0.0f, 1.0f};
        } else {
            axis_u = native_lighting::NativeVec3{1.0f, 0.0f, 0.0f};
            axis_v = native_lighting::NativeVec3{0.0f, 1.0f, 0.0f};
        }

        const std::array<native_lighting::NativeVec3, 4> unit_verts{
            to_native_vec3(face.vertices[0]),
            to_native_vec3(face.vertices[1]),
            to_native_vec3(face.vertices[2]),
            to_native_vec3(face.vertices[3])
        };
        const std::array<native_lighting::NativeVec2, 4> unit_uvs{
            to_native_vec2(face.uvs[0]),
            to_native_vec2(face.uvs[1]),
            to_native_vec2(face.uvs[2]),
            to_native_vec2(face.uvs[3])
        };

        const std::vector<native_lighting::MergedFaceQuad> merged =
            native_lighting::build_greedy_quads_for_face(
                key.face_index,
                bucket.u_min, bucket.u_max,
                bucket.v_min, bucket.v_max,
                key.slice,
                grid_cells,
                unit_verts,
                to_native_vec3(face.normal),
                unit_uvs,
                axis_u,
                axis_v
            );

        for (const native_lighting::MergedFaceQuad &mq : merged) {
            const int lu = mq.u_min - bucket.u_min;
            const int lv = mq.v_min - bucket.v_min;
            const size_t origin_idx = static_cast<size_t>(lv * nu + lu);
            auto pos_it = cell_base_pos.find(origin_idx);
            if (pos_it == cell_base_pos.end()) {
                continue;
            }
            const Vector3 &base_pos = pos_it->second;

            const Vector3 world_v[4] = {
                base_pos + to_godot_vec3(mq.corners[0]),
                base_pos + to_godot_vec3(mq.corners[1]),
                base_pos + to_godot_vec3(mq.corners[2]),
                base_pos + to_godot_vec3(mq.corners[3])
            };
            const Vector2 face_uv[4] = {
                to_godot_vec2(mq.uvs[0]),
                to_godot_vec2(mq.uvs[1]),
                to_godot_vec2(mq.uvs[2]),
                to_godot_vec2(mq.uvs[3])
            };
            const Color c(mq.brightness, mq.brightness, mq.brightness, 1.0f);
            const Color face_colors[4] = {c, c, c, c};

            SurfaceQuadAppender::append_quad(
                surface_map,
                mesh_data,
                mq.material_slot,
                world_v,
                face.normal,
                face_uv,
                face_colors,
                estimated_faces
            );
        }
    }
}

template void GreedySliceCollector::emit_surfaces(
    std::unordered_map<Material*, PureSurfaceData> &surface_map,
    const BlockMeshData &mesh_data,
    const std::vector<Vector3> &positions,
    const Vector3i &chunk_origin,
    float height,
    const std::unordered_set<Vector3i, Vector3iHash> &occupied_blocks,
    const std::unordered_set<Vector3i, Vector3iHash> &dirt_path_blocks,
    const std::unordered_set<Vector3i, Vector3iHash> &stair_blocks,
    const SkylightGrid *skylight_grid,
    int chunk_size,
    uint8_t loaded_neighbor_mask
);