#pragma once

#include "../surfaces/native_surface_layout.h"

#include <array>
#include <vector>

namespace native_lighting {
    struct FaceCellSample {
        bool visible = false;
        int material_slot = 0;
        float brightness = 1.0f;
    };

    struct MergedFaceQuad {
        int face_index = 0;
        int material_slot = 0;
        int u_min = 0;
        int v_min = 0;
        int width = 1;
        int height = 1;
        int slice_coord = 0;
        float brightness = 1.0f;
        std::array<NativeVec3, 4> corners{};
        NativeVec3 normal{};
        std::array<NativeVec2, 4> uvs{};
    };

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
        float brightness_epsilon = 0.002f
    );
}