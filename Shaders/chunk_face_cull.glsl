#[compute]
#version 450

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(push_constant, std430) uniform PushConstants {
    uint total_blocks;
    uint _pad0;
    uint _pad1;
    uint _pad2;
    uint occupancy_capacity;
    uint _pad3;
    uint _pad4;
    uint _pad5;
} pc;

layout(set = 0, binding = 0, std430) readonly buffer BlockCoords {
    ivec4 coords[]; // xyz = grid_pos, w = type_id
} in_blocks;

layout(set = 0, binding = 1, std430) readonly buffer TypeFlags {
    uint flags[]; // FLAT_BLOCK_FLAG_*
} in_type_flags;

layout(set = 0, binding = 2, std430) buffer AtomicCounters {
    uint vertex_count;
    uint index_count;
} counters;

layout(set = 0, binding = 3, std430) writeonly buffer VertexOut {
    float data[];
} out_vertices;

layout(set = 0, binding = 6, std430) readonly buffer SkylightValues {
    float values[];
} in_skylight;

layout(set = 0, binding = 4, std430) writeonly buffer IndexOut {
    uint indices[];
} out_indices;

layout(set = 0, binding = 5, std430) readonly buffer OccupancyHash {
    ivec4 cells[];
} occupancy;

const ivec3 FACE_NORMALS[6] = ivec3[6](
    ivec3( 1,  0,  0),
    ivec3(-1,  0,  0),
    ivec3( 0,  1,  0),
    ivec3( 0, -1,  0),
    ivec3( 0,  0,  1),
    ivec3( 0,  0, -1)
);

const vec3 FACE_CORNERS[6][4] = vec3[6][4](
    // +X
    vec3[4](vec3(1,0,1), vec3(1,0,0), vec3(1,1,0), vec3(1,1,1)),
    // -X
    vec3[4](vec3(0,0,0), vec3(0,0,1), vec3(0,1,1), vec3(0,1,0)),
    // +Y
    vec3[4](vec3(0,1,1), vec3(1,1,1), vec3(1,1,0), vec3(0,1,0)),
    // -Y
    vec3[4](vec3(0,0,0), vec3(1,0,0), vec3(1,0,1), vec3(0,0,1)),
    // +Z
    vec3[4](vec3(0,0,1), vec3(1,0,1), vec3(1,1,1), vec3(0,1,1)),
    // -Z
    vec3[4](vec3(1,0,0), vec3(0,0,0), vec3(0,1,0), vec3(1,1,0))
);

const vec2 FACE_UVS[4] = vec2[4](
    vec2(0.0, 1.0),
    vec2(1.0, 1.0),
    vec2(1.0, 0.0),
    vec2(0.0, 0.0)
);

const float FACE_SHADE[6] = float[6](
    0.85, // +X
    0.85, // -X
    1.00, // +Y
    0.65, // -Y
    0.90, // +Z
    0.90  // -Z
);

const uint QUAD_TRIS[6] = uint[6](0u, 2u, 1u, 0u, 3u, 2u);

bool is_neighbor_occupying(ivec3 target_pos) {
    if (pc.occupancy_capacity == 0u) {
        return false;
    }
    uint mask = pc.occupancy_capacity - 1u;
    uint hash = uint(target_pos.x) * 73856093u ^
                uint(target_pos.y) * 19349663u ^
                uint(target_pos.z) * 83492791u;
    uint slot = hash & mask;
    for (uint probe = 0u; probe < pc.occupancy_capacity; ++probe) {
        ivec4 cell = occupancy.cells[slot];
        if (cell.w == 0) {
            return false;
        }
        if (all(equal(cell.xyz, target_pos))) {
            return true;
        }
        slot = (slot + 1u) & mask;
    }
    return false;
}

void write_vertex(uint v_idx, vec3 pos, vec3 normal, vec2 uv, uint type_id, uint face_index, vec4 color) {
    uint base = v_idx * 16u;
    out_vertices.data[base + 0u] = pos.x;
    out_vertices.data[base + 1u] = pos.y;
    out_vertices.data[base + 2u] = pos.z;
    out_vertices.data[base + 3u] = 0.0;

    out_vertices.data[base + 4u] = normal.x;
    out_vertices.data[base + 5u] = normal.y;
    out_vertices.data[base + 6u] = normal.z;
    out_vertices.data[base + 7u] = 0.0;

    out_vertices.data[base + 8u] = uv.x;
    out_vertices.data[base + 9u] = uv.y;
    out_vertices.data[base + 10u] = float(type_id);
    out_vertices.data[base + 11u] = float(face_index);

    out_vertices.data[base + 12u] = color.r;
    out_vertices.data[base + 13u] = color.g;
    out_vertices.data[base + 14u] = color.b;
    out_vertices.data[base + 15u] = color.a;
}

void main() {
    uint idx = gl_GlobalInvocationID.x;
    if (idx >= pc.total_blocks) {
        return;
    }

    ivec4 block_info = in_blocks.coords[idx];
    if (block_info.w < 0) {
        return;
    }
    ivec3 base_pos = block_info.xyz;
    uint type_id = uint(block_info.w);
    if (type_id >= uint(in_type_flags.flags.length())) {
        return;
    }
    uint b_flags = in_type_flags.flags[type_id];

    const uint FLAG_STAIR = 1u << 1;
    if ((b_flags & FLAG_STAIR) != 0u) {
        return;
    }

    float sky_light = (idx < uint(in_skylight.values.length()))
        ? clamp(in_skylight.values[idx], 0.0, 1.0)
        : 1.0;
    float base_shaded = mix(0.15, 1.0, sky_light);

    uint max_vertices = pc.total_blocks * 24u;
    uint max_indices = pc.total_blocks * 36u;

    for (int f = 0; f < 6; ++f) {
        ivec3 n_pos = base_pos + FACE_NORMALS[f];
        if (is_neighbor_occupying(n_pos)) {
            continue;
        }

        uint v_base = atomicAdd(counters.vertex_count, 4u);
        uint i_base = atomicAdd(counters.index_count, 6u);

        if (v_base + 4u > max_vertices || i_base + 6u > max_indices) {
            continue;
        }

        float shaded = clamp(base_shaded * FACE_SHADE[f], 0.0, 1.0);
        vec4 v_color = vec4(shaded, shaded, shaded, 1.0);

        vec3 nrm = vec3(FACE_NORMALS[f]);
        for (int c = 0; c < 4; ++c) {
            vec3 v_pos = vec3(base_pos) + FACE_CORNERS[f][c];
            write_vertex(v_base + uint(c), v_pos, nrm, FACE_UVS[c], type_id, uint(f), v_color);
        }

        for (int t = 0; t < 6; ++t) {
            out_indices.indices[i_base + uint(t)] = v_base + QUAD_TRIS[t];
        }
    }
}