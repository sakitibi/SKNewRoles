#include "surface_quad_appender.h"
#include "../../mesh/mesh_process_timer.h"

using namespace godot;

Ref<Material> SurfaceQuadAppender::resolve_face_material(
    const BlockMeshData &mesh_data,
    int face_index
) {
    if (!mesh_data.valid || mesh_data.materials.empty()) {
        return Ref<Material>();
    }

    const int mat_count = static_cast<int>(mesh_data.materials.size());
    if (mat_count == 1) {
        return mesh_data.materials[0];
    }
    if (face_index >= 0 && face_index < mat_count && mesh_data.materials[face_index].is_valid()) {
        return mesh_data.materials[face_index];
    }
    return mesh_data.materials[0].is_valid() ? mesh_data.materials[0] : Ref<Material>();
}

void SurfaceQuadAppender::append_quad(
    std::unordered_map<Material*, PureSurfaceData> &surface_map,
    const BlockMeshData &mesh_data,
    int face_index,
    const Vector3 v[4],
    const Vector3 &normal,
    const Vector2 uv[4],
    const Color colors[4],
    size_t estimated_faces
) {
    MeshProcessTimer timer("[SurfaceQuadAppender] append_quad");
    Ref<Material> face_mat = resolve_face_material(mesh_data, face_index);
    if (face_mat.is_null()) {
        face_mat = BlockMeshCache::get_default_material();
    }
    if (face_mat.is_null()) {
        return;
    }

    Material *mat_ptr = face_mat.ptr();
    PureSurfaceData &surf = surface_map[mat_ptr];
    surf.material = face_mat;

    if (surf.vertices.capacity() == 0) {
        surf.vertices.reserve(estimated_faces * 4);
        surf.normals.reserve(estimated_faces * 4);
        surf.uvs.reserve(estimated_faces * 4);
        surf.colors.reserve(estimated_faces * 4);
        surf.indices.reserve(estimated_faces * 6);
    }

    const int base_idx = surf.vertex_count;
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