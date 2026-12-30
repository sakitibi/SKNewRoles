#include "native_greedy_mesher.h"
#include "../../mesh/mesh_process_timer.h"

#include <algorithm>
#include <cmath>

using namespace godot;

namespace native_lighting {
    namespace {
        inline bool same_sample(const FaceCellSample &a, const FaceCellSample &b, float eps) {
            if (!a.visible || !b.visible) {
                return false;
            }
            if (a.material_slot != b.material_slot) {
                return false;
            }
            return std::fabs(a.brightness - b.brightness) <= eps;
        }

        inline NativeVec3 add_scaled(const NativeVec3 &base, const NativeVec3 &dir, float scale) {
            return NativeVec3{
                base.x + dir.x * scale,
                base.y + dir.y * scale,
                base.z + dir.z * scale
            };
        }
    }

    std::vector<MergedFaceQuad> build_greedy_quads_for_face(
        int face_index,
        int u_start, int u_end,
        int v_start, int v_end,
        int slice_coord,
        const std::vector<FaceCellSample> &slice_cells,
        const std::array<NativeVec3, 4> &unit_face_verts,
        const NativeVec3 &face_normal,
        const std::array<NativeVec2, 4> &unit_face_uvs,
        const NativeVec3 &axis_u,
        const NativeVec3 &axis_v,
        float brightness_epsilon
    ) {
        MeshProcessTimer timer("[NativeGreedyMesher] build_greedy_quads_for_face");
        std::vector<MergedFaceQuad> out;
        const int nu = u_end - u_start + 1;
        const int nv = v_end - v_start + 1;
        if (nu <= 0 || nv <= 0 || slice_cells.size() < static_cast<std::size_t>(nu * nv)) {
            return out;
        }

        std::vector<uint8_t> visited(static_cast<std::size_t>(nu * nv), 0u);

        auto idx_of = [nu](int lu, int lv) -> std::size_t {
            return static_cast<std::size_t>(lv * nu + lu);
        };

        for (int lv = 0; lv < nv; ++lv) {
            for (int lu = 0; lu < nu; ++lu) {
                const std::size_t start_idx = idx_of(lu, lv);
                if (visited[start_idx]) {
                    continue;
                }
                const FaceCellSample &seed = slice_cells[start_idx];
                if (!seed.visible) {
                    visited[start_idx] = 1u;
                    continue;
                }

                int w = 1;
                while (lu + w < nu) {
                    const std::size_t n_idx = idx_of(lu + w, lv);
                    if (visited[n_idx] || !same_sample(seed, slice_cells[n_idx], brightness_epsilon)) {
                        break;
                    }
                    ++w;
                }

                int h = 1;
                bool can_grow_v = true;
                while (lv + h < nv && can_grow_v) {
                    for (int k = 0; k < w; ++k) {
                        const std::size_t r_idx = idx_of(lu + k, lv + h);
                        if (visited[r_idx] || !same_sample(seed, slice_cells[r_idx], brightness_epsilon)) {
                            can_grow_v = false;
                            break;
                        }
                    }
                    if (can_grow_v) {
                        ++h;
                    }
                }

                for (int dv = 0; dv < h; ++dv) {
                    for (int du = 0; du < w; ++du) {
                        visited[idx_of(lu + du, lv + dv)] = 1u;
                    }
                }

                const float fw = static_cast<float>(w);
                const float fh = static_cast<float>(h);

                std::array<NativeVec3, 4> corners{};
                for (int c = 0; c < 4; ++c) {
                    NativeVec3 p = unit_face_verts[c];
                    if (std::fabs(axis_u.x) > 0.5f && std::fabs(p.x) > 0.25f) {
                        p.x += (p.x > 0.0f ? 1.0f : -1.0f) * (fw - 1.0f);
                    }
                    if (std::fabs(axis_u.y) > 0.5f && std::fabs(p.y) > 0.25f) {
                        p.y += (p.y > 0.0f ? 1.0f : -1.0f) * (fw - 1.0f);
                    }
                    if (std::fabs(axis_u.z) > 0.5f && std::fabs(p.z) > 0.25f) {
                        p.z += (p.z > 0.0f ? 1.0f : -1.0f) * (fw - 1.0f);
                    }

                    if (std::fabs(axis_v.x) > 0.5f && std::fabs(p.x) > 0.25f) {
                        p.x += (p.x > 0.0f ? 1.0f : -1.0f) * (fh - 1.0f);
                    }
                    if (std::fabs(axis_v.y) > 0.5f && std::fabs(p.y) > 0.25f) {
                        p.y += (p.y > 0.0f ? 1.0f : -1.0f) * (fh - 1.0f);
                    }
                    if (std::fabs(axis_v.z) > 0.5f && std::fabs(p.z) > 0.25f) {
                        p.z += (p.z > 0.0f ? 1.0f : -1.0f) * (fh - 1.0f);
                    }
                    corners[c] = p;
                }

                std::array<NativeVec2, 4> scaled_uvs = unit_face_uvs;
                for (int c = 0; c < 4; ++c) {
                    scaled_uvs[c].x *= fw;
                    scaled_uvs[c].y *= fh;
                }

                out.push_back(MergedFaceQuad{
                    face_index,
                    seed.material_slot,
                    u_start + lu,
                    v_start + lv,
                    w,
                    h,
                    slice_coord,
                    seed.brightness,
                    corners,
                    face_normal,
                    scaled_uvs
                });
            }
        }

        return out;
    }
}