#include "chunk_node_applier.h"
#include "../mesh/mesh_process_timer.h"
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/static_body3d.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/concave_polygon_shape3d.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/base_material3d.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <functional>
#include <unordered_map>
#include <vector>

using namespace godot;

namespace {
    constexpr float MIN_BRIGHTNESS_FOR_NIGHT_ATTENUATION = 0.25f;

    struct SurfaceKey {
        Material *material = nullptr;
        bool preserve_baked_lighting = false;

        bool operator==(const SurfaceKey &other) const {
            return material == other.material &&
                preserve_baked_lighting == other.preserve_baked_lighting;
        }
    };

    struct SurfaceKeyHash {
        size_t operator()(const SurfaceKey &key) const {
            const size_t material_hash = std::hash<Material *>{}(key.material);
            return material_hash ^ (key.preserve_baked_lighting ? 0x9e3779b9u : 0u);
        }
    };

    void append_surface(
        PureSurfaceData &target,
        const PureSurfaceData &source
    ) {
        if (target.material.is_null()) {
            target.material = source.material;
        }

        const int base_index_offset = target.vertex_count;
        target.vertices.insert(target.vertices.end(), source.vertices.begin(), source.vertices.end());
        target.normals.insert(target.normals.end(), source.normals.begin(), source.normals.end());
        target.uvs.insert(target.uvs.end(), source.uvs.begin(), source.uvs.end());

        if (source.colors.size() == source.vertices.size()) {
            target.colors.insert(target.colors.end(), source.colors.begin(), source.colors.end());
        } else {
            target.colors.insert(
                target.colors.end(),
                source.vertices.size(),
                Color(1.0f, 1.0f, 1.0f, 1.0f)
            );
        }

        for (int32_t index : source.indices) {
            target.indices.push_back(index + base_index_offset);
        }
        target.vertex_count += source.vertex_count;
    }

    void append_quad(
        PureSurfaceData &target,
        const PureSurfaceData &source,
        size_t quad_index
    ) {
        if (target.material.is_null()) {
            target.material = source.material;
        }

        const size_t vertex_start = quad_index * 4;
        const size_t index_start = quad_index * 6;
        const int32_t base_index_offset = target.vertex_count;
        for (size_t corner = 0; corner < 4; ++corner) {
            target.vertices.push_back(source.vertices[vertex_start + corner]);
            target.normals.push_back(source.normals[vertex_start + corner]);
            target.uvs.push_back(source.uvs[vertex_start + corner]);
            target.colors.push_back(source.colors[vertex_start + corner]);
        }
        for (size_t index = 0; index < 6; ++index) {
            target.indices.push_back(
                base_index_offset +
                source.indices[index_start + index] -
                static_cast<int32_t>(vertex_start)
            );
        }
        target.vertex_count += 4;
    }
}

void ChunkNodeApplier::apply_chunk_data_to_node(Node3D *parent_node, const PureChunkData &built_data) {
    if (!parent_node) return;

    apply_collision_data_to_node(parent_node, built_data.collision_faces);
    apply_mesh_data_to_node(parent_node, built_data);
}

void ChunkNodeApplier::apply_collision_data_to_node(Node3D *parent_node, const PackedVector3Array &collision_faces) {
    if (!parent_node || collision_faces.is_empty()) return;

    StaticBody3D *static_body = memnew(StaticBody3D);
    static_body->set_name("ChunkStaticBody");

    CollisionShape3D *collision_shape = memnew(CollisionShape3D);
    Ref<ConcavePolygonShape3D> concave_shape;
    concave_shape.instantiate();
    concave_shape->set_faces(collision_faces);

    collision_shape->set_shape(concave_shape);
    static_body->add_child(collision_shape);

    parent_node->add_child(static_body);
}

void ChunkNodeApplier::apply_mesh_data_to_node(Node3D *parent_node, const PureChunkData &built_data) {
    if (!parent_node) return;
    MeshProcessTimer timer("[ChunkNodeApplier] mesh upload and node creation");
    std::unordered_map<SurfaceKey, PureSurfaceData, SurfaceKeyHash> merged_surfaces;

    for (const auto &block_pair : built_data.block_surfaces) {
        const auto &surfaces = block_pair.second;
        for (const auto &surf : surfaces) {
            if (surf.vertices.empty() || surf.material.is_null()) continue;

            const bool can_split_by_lighting =
                surf.vertices.size() % 4 == 0 &&
                surf.normals.size() == surf.vertices.size() &&
                surf.uvs.size() == surf.vertices.size() &&
                surf.colors.size() == surf.vertices.size() &&
                surf.indices.size() == (surf.vertices.size() / 4) * 6;

            if (!can_split_by_lighting) {
                append_surface(merged_surfaces[SurfaceKey{surf.material.ptr(), false}], surf);
                continue;
            }

            bool indices_match_quads = true;
            const size_t quad_count = surf.vertices.size() / 4;
            for (size_t quad = 0; quad < quad_count && indices_match_quads; ++quad) {
                const int32_t first_vertex = static_cast<int32_t>(quad * 4);
                for (size_t index = 0; index < 6; ++index) {
                    const int32_t vertex_index = surf.indices[quad * 6 + index];
                    if (vertex_index < first_vertex || vertex_index >= first_vertex + 4) {
                        indices_match_quads = false;
                        break;
                    }
                }
            }

            if (!indices_match_quads) {
                append_surface(merged_surfaces[SurfaceKey{surf.material.ptr(), false}], surf);
                continue;
            }

            for (size_t quad = 0; quad < quad_count; ++quad) {
                const size_t color_start = quad * 4;
                const float brightness = (
                    surf.colors[color_start].r +
                    surf.colors[color_start + 1].r +
                    surf.colors[color_start + 2].r +
                    surf.colors[color_start + 3].r
                ) * 0.25f;
                const bool preserve_baked_lighting =
                    brightness < MIN_BRIGHTNESS_FOR_NIGHT_ATTENUATION;
                append_quad(
                    merged_surfaces[SurfaceKey{surf.material.ptr(), preserve_baked_lighting}],
                    surf,
                    quad
                );
            }
        }
    }

    if (merged_surfaces.empty()) return;

    Ref<ArrayMesh> array_mesh;
    array_mesh.instantiate();

    for (const auto &pair : merged_surfaces) {
        const PureSurfaceData &surf = pair.second;
        if (surf.vertices.empty()) continue;

        PackedVector3Array v_arr;
        v_arr.resize(surf.vertices.size());
        for (size_t i = 0; i < surf.vertices.size(); ++i) {
            v_arr[i] = surf.vertices[i];
        }

        PackedVector3Array n_arr;
        n_arr.resize(surf.normals.size());
        for (size_t i = 0; i < surf.normals.size(); ++i) {
            n_arr[i] = surf.normals[i];
        }

        PackedVector2Array uv_arr;
        uv_arr.resize(surf.uvs.size());
        for (size_t i = 0; i < surf.uvs.size(); ++i) {
            uv_arr[i] = surf.uvs[i];
        }

        PackedColorArray c_arr;
        c_arr.resize(surf.vertices.size());
        for (size_t i = 0; i < surf.vertices.size(); ++i) {
            c_arr[i] = (i < surf.colors.size()) ? surf.colors[i] : Color(1.0f, 1.0f, 1.0f, 1.0f);
        }

        PackedInt32Array i_arr;
        i_arr.resize(surf.indices.size());
        for (size_t i = 0; i < surf.indices.size(); ++i) {
            i_arr[i] = surf.indices[i];
        }

        Array surface_arrays;
        surface_arrays.resize(Mesh::ARRAY_MAX);
        surface_arrays[Mesh::ARRAY_VERTEX] = v_arr;
        surface_arrays[Mesh::ARRAY_NORMAL] = n_arr;
        surface_arrays[Mesh::ARRAY_TEX_UV] = uv_arr;
        surface_arrays[Mesh::ARRAY_COLOR] = c_arr;
        surface_arrays[Mesh::ARRAY_INDEX] = i_arr;

        int surf_idx = array_mesh->get_surface_count();
        array_mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, surface_arrays);

        if (surf.material.is_valid()) {
            Ref<Material> applied_mat = surf.material;
            Ref<BaseMaterial3D> base_mat = surf.material;
            if (base_mat.is_valid()) {
                Ref<BaseMaterial3D> dup_mat = base_mat->duplicate();
                if (dup_mat.is_valid()) {
                    dup_mat->set_flag(BaseMaterial3D::FLAG_UV1_USE_TRIPLANAR, false);
                    dup_mat->set_flag(BaseMaterial3D::FLAG_UV1_USE_WORLD_TRIPLANAR, false);
                    dup_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
                    dup_mat->set_shading_mode(pair.first.preserve_baked_lighting
                        ? BaseMaterial3D::SHADING_MODE_UNSHADED
                        : BaseMaterial3D::SHADING_MODE_PER_PIXEL);
                    applied_mat = dup_mat;
                }
            }
            array_mesh->surface_set_material(surf_idx, applied_mat);
        }
    }

    MeshInstance3D *mi = memnew(MeshInstance3D);
    mi->set_mesh(array_mesh);
    parent_node->add_child(mi);
}