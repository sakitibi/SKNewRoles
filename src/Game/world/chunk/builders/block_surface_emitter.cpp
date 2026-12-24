#include "block_surface_emitter.h"
#include "stair_mesh_builder.h"
#include "chunk_mesh_processor.h"
#include "../../cube_mesh_utils.h"
#include "../block_collision_shape.h"
#include "../../cycle/skylight_grid.h"
#include <cmath>
#include <vector>

using namespace godot;

namespace {
    inline Vector3i to_grid_pos(const Vector3 &v) {
        return Vector3i(
            static_cast<int>(std::round(v.x)),
            static_cast<int>(std::round(v.y)),
            static_cast<int>(std::round(v.z))
        );
    }

    inline bool is_dirt_path_id(const std::string &block_id) {
        return block_id == "minecraft:dirt_path" ||
            block_id.find("dirt_path") != std::string::npos ||
            block_id.find("DirtPath") != std::string::npos;
    }

    inline Color sample_face_color(const SkylightGrid *skylight_grid, const Vector3i &sample_pos, float min_brightness = 0.15f) {
        if (!skylight_grid) {
            return Color(1.0f, 1.0f, 1.0f, 1.0f);
        }
        float sky_norm = skylight_grid->get_skylight_normalized(sample_pos);
        float brightness = min_brightness + (1.0f - min_brightness) * sky_norm;
        return Color(brightness, brightness, brightness, 1.0f);
    }
}

String BlockSurfaceEmitter::resolve_scene_path(
    const std::string &block_id,
    const HashMap<String, String> &registry_map
) {
    std::string base_id = block_id;
    size_t bracket_pos = base_id.find('[');
    if (bracket_pos != std::string::npos) {
        base_id = base_id.substr(0, bracket_pos);
    }

    String godot_block_id = String::utf8(base_id.c_str());
    String lookup_id = godot_block_id.replace("minecraft:", "");

    if (registry_map.has(godot_block_id)) {
        return registry_map[godot_block_id];
    }
    if (registry_map.has(lookup_id)) {
        return registry_map[lookup_id];
    }
    if (registry_map.has("default")) {
        return registry_map["default"];
    }
    return "";
}

Ref<Material> BlockSurfaceEmitter::resolve_face_material(
    const BlockMeshData &mesh_data,
    int face_index
) {
    if (!mesh_data.valid || mesh_data.materials.empty()) {
        return Ref<Material>();
    }

    int mat_count = static_cast<int>(mesh_data.materials.size());
    if (mat_count == 1) return mesh_data.materials[0];
    if (face_index >= 0 && face_index < mat_count && mesh_data.materials[face_index].is_valid()) {
        return mesh_data.materials[face_index];
    }
    return mesh_data.materials[0].is_valid() ? mesh_data.materials[0] : Ref<Material>();
}

void BlockSurfaceEmitter::append_quad(
    std::unordered_map<Material*, PureSurfaceData> &surface_map,
    const BlockMeshData &mesh_data,
    int face_index,
    const Vector3 v[4],
    const Vector3 &normal,
    const Vector2 uv[4],
    const Color colors[4],
    size_t estimated_faces
) {
    Ref<Material> face_mat = resolve_face_material(mesh_data, face_index);
    if (face_mat.is_null()) {
        face_mat = BlockMeshCache::get_default_material();
    }
    if (face_mat.is_null()) return;

    Material* mat_ptr = face_mat.ptr();
    PureSurfaceData &surf = surface_map[mat_ptr];
    surf.material = face_mat;

    if (surf.vertices.capacity() == 0) {
        surf.vertices.reserve(estimated_faces * 4);
        surf.normals.reserve(estimated_faces * 4);
        surf.uvs.reserve(estimated_faces * 4);
        surf.colors.reserve(estimated_faces * 4);
        surf.indices.reserve(estimated_faces * 6);
    }

    int base_idx = surf.vertex_count;
    for (int i = 0; i < 4; ++i) {
        surf.vertices.push_back(v[i]);
        surf.normals.push_back(normal);
        surf.uvs.push_back(uv[i]);
        surf.colors.push_back(colors ? colors[i] : Color(1.0f, 1.0f, 1.0f, 1.0f));
    }

    surf.indices.push_back(base_idx + 0);
    surf.indices.push_back(base_idx + 1);
    surf.indices.push_back(base_idx + 2);
    surf.indices.push_back(base_idx + 0);
    surf.indices.push_back(base_idx + 2);
    surf.indices.push_back(base_idx + 3);

    surf.vertex_count += 4;
}

template <typename HashT>
std::vector<PureSurfaceData> BlockSurfaceEmitter::build_block_surfaces(
    const std::string &block_id,
    const std::vector<Vector3> &positions,
    const HashMap<String, String> &registry_map,
    const std::unordered_set<Vector3i, HashT> &occupied_blocks,
    const std::unordered_set<Vector3i, HashT> &dirt_path_blocks,
    const std::unordered_set<Vector3i, HashT> &stair_blocks,
    const SkylightGrid *skylight_grid,
    const Vector3i &chunk_origin
) {
    std::vector<PureSurfaceData> surfaces_list;
    if (positions.empty()) return surfaces_list;

    String scene_path = resolve_scene_path(block_id, registry_map);
    BlockShapeKind shape_kind = BlockCollisionShape::detect_shape_kind(block_id);
    bool is_stair = StairMeshBuilder::is_stair_shape(shape_kind);
    bool is_dirt_path = is_dirt_path_id(block_id);
    float height = is_dirt_path ? 0.938f : 1.0f;

    Vector<CubeFaceData> cube_faces;
    std::vector<StairQuad> stair_quads;
    if (is_stair) {
        StairMeshBuilder::build_stair_quads(shape_kind, stair_quads);
    } else {
        cube_faces = CubeMeshUtils::get_cube_faces(height);
    }

    BlockMeshData mesh_data = BlockMeshCache::get_block_mesh_data(scene_path);
    std::unordered_map<Material*, PureSurfaceData> surface_map;

    for (const Vector3 &pos : positions) {
        Vector3i grid_pos = to_grid_pos(pos);
        grid_pos.x += chunk_origin.x;
        grid_pos.z += chunk_origin.z;

        if (is_stair) {
            Vector3 block_center(pos.x + 0.5f, pos.y + 0.5f, pos.z + 0.5f);
            size_t estimated_faces = positions.size() * stair_quads.size();

            for (const StairQuad &q : stair_quads) {
                Vector3 world_v[4] = {
                    block_center + q.v[0],
                    block_center + q.v[1],
                    block_center + q.v[2],
                    block_center + q.v[3]
                };
                Vector3i normal_dir(
                    static_cast<int>(std::round(q.normal.x)),
                    static_cast<int>(std::round(q.normal.y)),
                    static_cast<int>(std::round(q.normal.z))
                );
                Color c = sample_face_color(skylight_grid, grid_pos + normal_dir, 0.05f);
                Color face_colors[4] = {c, c, c, c};
                append_quad(surface_map, mesh_data, q.mat_slot, world_v, q.normal, q.uv, face_colors, estimated_faces);
            }
        } else {
            size_t estimated_faces = positions.size();

            for (int f = 0; f < 6; ++f) {
                const CubeFaceData &face = cube_faces[f];
                Vector3i neighbor_pos = grid_pos + face.dir;

                bool is_occluded =
                    occupied_blocks.find(neighbor_pos) != occupied_blocks.end() &&
                    dirt_path_blocks.find(neighbor_pos) == dirt_path_blocks.end() &&
                    stair_blocks.find(neighbor_pos) == stair_blocks.end();

                if (is_occluded) {
                    continue;
                }

                Vector3 world_v[4] = {
                    pos + face.vertices[0],
                    pos + face.vertices[1],
                    pos + face.vertices[2],
                    pos + face.vertices[3]
                };
                Vector2 face_uv[4] = {
                    face.uvs[0], face.uvs[1], face.uvs[2], face.uvs[3]
                };
                Color c = sample_face_color(skylight_grid, neighbor_pos);
                Color face_colors[4] = {c, c, c, c};
                append_quad(surface_map, mesh_data, f, world_v, face.normal, face_uv, face_colors, estimated_faces);
            }
        }
    }

    surfaces_list.reserve(surface_map.size());
    for (const auto &S : surface_map) {
        if (!S.second.vertices.empty()) {
            surfaces_list.push_back(S.second);
        }
    }

    return surfaces_list;
}

template std::vector<PureSurfaceData> BlockSurfaceEmitter::build_block_surfaces<Vector3iHash>(
    const std::string &block_id,
    const std::vector<Vector3> &positions,
    const HashMap<String, String> &registry_map,
    const std::unordered_set<Vector3i, Vector3iHash> &occupied_blocks,
    const std::unordered_set<Vector3i, Vector3iHash> &dirt_path_blocks,
    const std::unordered_set<Vector3i, Vector3iHash> &stair_blocks,
    const SkylightGrid *skylight_grid,
    const Vector3i &chunk_origin
);