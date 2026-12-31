#include "gpu_chunk_surface_assembler.h"
#include "../surfaces/block_surface_emitter.h"
#include "../surfaces/surface_quad_appender.h"
#include "../../collision/chunk_collision_builder.h"
#include "../../../../../Blocks/block_mesh_cache.h"
#include "../../../../../Blocks/block_registry.h"

#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>

using namespace godot;

namespace {
    inline int to_grid_coord(float v) {
        return static_cast<int>(std::floor(v + 0.001f));
    }

    inline Vector3i normal_to_dir(const Vector3 &n) {
        return Vector3i(
            static_cast<int>(std::round(n.x)),
            static_cast<int>(std::round(n.y)),
            static_cast<int>(std::round(n.z))
        );
    }

    inline Color compute_face_skylight_color(
        const SkylightGrid *skylight_grid,
        const Vector3 quad_verts[4],
        const Vector3 &face_normal,
        const Color &fallback_color,
        const Vector3i &chunk_origin,
        int chunk_size,
        uint8_t loaded_neighbor_mask,
        float min_brightness = 0.08f
    ) {
        if (!skylight_grid) {
            return fallback_color;
        }

        Vector3 center = (quad_verts[0] + quad_verts[1] + quad_verts[2] + quad_verts[3]) * 0.25f;
        Vector3 inside_point = center - face_normal * 0.5f;
        Vector3i block_pos(
            chunk_origin.x + to_grid_coord(inside_point.x),
            to_grid_coord(inside_point.y),
            chunk_origin.z + to_grid_coord(inside_point.z)
        );

        Vector3i dir = normal_to_dir(face_normal);
        Vector3i neighbor_pos = block_pos + dir;

        float sky_norm = std::clamp(skylight_grid->get_skylight_normalized(neighbor_pos), 0.0f, 1.0f);
        if (!skylight_grid->contains(neighbor_pos)) {
            const bool known_neighbor_air =
                ((neighbor_pos.x < chunk_origin.x) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_WEST)) ||
                ((neighbor_pos.x >= chunk_origin.x + chunk_size) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_EAST)) ||
                ((neighbor_pos.z < chunk_origin.z) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_NORTH)) ||
                ((neighbor_pos.z >= chunk_origin.z + chunk_size) && (loaded_neighbor_mask & CHUNK_NEIGHBOR_SOUTH));
            if (known_neighbor_air && neighbor_pos.y >= -64 && neighbor_pos.y <= 320) {
                sky_norm = 1.0f;
            }
        }

        float brightness = min_brightness + (1.0f - min_brightness) * sky_norm;
        return Color(brightness, brightness, brightness, 1.0f);
    }
}

bool GpuChunkSurfaceAssembler::assemble_chunk_data(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const FlatChunkBlockBuffer &flat,
    const std::vector<Vector3> &vertices,
    const std::vector<Vector3> &normals,
    const std::vector<Vector2> &uvs,
    const std::vector<Color> &colors,
    const std::vector<int32_t> &indices,
    const std::vector<uint32_t> &type_ids,
    const std::vector<uint32_t> &face_indices,
    PureChunkData &out_result,
    const SkylightGrid *skylight_grid,
    const Vector3i &chunk_origin,
    int chunk_size,
    uint8_t loaded_neighbor_mask,
    bool include_collision
) {
    if (vertices.empty() && indices.empty() && normals.empty() && uvs.empty() &&
        colors.empty() && type_ids.empty() && face_indices.empty()) {
        PureChunkData built;
        if (include_collision) {
            built.collision_faces = ChunkCollisionBuilder::build_collision_faces(categorized_positions);
        }
        out_result = std::move(built);
        return true;
    }

    if (vertices.empty() || indices.empty() ||
        vertices.size() != normals.size() ||
        vertices.size() != uvs.size() ||
        vertices.size() != colors.size() ||
        vertices.size() != type_ids.size() ||
        vertices.size() != face_indices.size() ||
        indices.size() % 6 != 0) {
        UtilityFunctions::printerr(vformat(
            "[GpuChunkSurfaceAssembler] Invalid mesh buffer sizes: vertices=%d normals=%d uvs=%d colors=%d type_ids=%d face_indices=%d indices=%d",
            static_cast<int64_t>(vertices.size()), static_cast<int64_t>(normals.size()),
            static_cast<int64_t>(uvs.size()), static_cast<int64_t>(colors.size()),
            static_cast<int64_t>(type_ids.size()), static_cast<int64_t>(face_indices.size()),
            static_cast<int64_t>(indices.size())
        ));
        return false;
    }

    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();
    std::vector<std::vector<Ref<Material>>> type_materials(flat.block_type_names.size());
    static constexpr uint32_t shader_to_material_face[6] = {4, 5, 0, 1, 2, 3};

    for (size_t type_id = 0; type_id < flat.block_type_names.size(); ++type_id) {
        String scene_path = BlockSurfaceEmitter::resolve_scene_path(
            flat.block_type_names[type_id],
            registry_map
        );
        BlockMeshData mesh_data = BlockMeshCache::get_block_mesh_data(scene_path);
        type_materials[type_id].resize(6);
        for (int face = 0; face < 6; ++face) {
            type_materials[type_id][face] = SurfaceQuadAppender::resolve_face_material(
                mesh_data,
                shader_to_material_face[face]
            );
        }
    }

    std::unordered_map<Material *, PureSurfaceData> merged_surfaces;
    for (size_t quad = 0; quad < indices.size(); quad += 6) {
        const int32_t first_vertex = indices[quad];
        if (first_vertex < 0 || static_cast<size_t>(first_vertex) >= vertices.size()) {
            UtilityFunctions::printerr("[GpuChunkSurfaceAssembler] Quad index references a vertex outside the vertex buffer.");
            return false;
        }

        const uint32_t type_id = type_ids[first_vertex];
        const uint32_t face_index = face_indices[first_vertex];
        if (type_id >= type_materials.size() || face_index >= 6) {
            UtilityFunctions::printerr(vformat(
                "[GpuChunkSurfaceAssembler] Invalid material lookup: type_id=%d face_index=%d type_count=%d",
                static_cast<int64_t>(type_id), static_cast<int64_t>(face_index),
                static_cast<int64_t>(type_materials.size())
            ));
            return false;
        }

        Ref<Material> material = type_materials[type_id][face_index];
        if (material.is_null()) {
            material = BlockMeshCache::get_default_material();
        }
        if (material.is_null()) {
            UtilityFunctions::printerr(vformat(
                "[GpuChunkSurfaceAssembler] No material available for type_id=%d face_index=%d",
                static_cast<int64_t>(type_id), static_cast<int64_t>(face_index)
            ));
            return false;
        }

        PureSurfaceData &surface = merged_surfaces[material.ptr()];
        surface.material = material;
        const int32_t base_index = surface.vertex_count;

        Vector3 quad_v[4];
        Vector3 quad_n[4];
        Vector2 quad_uv[4];
        Color quad_c[4];

        for (size_t corner = 0; corner < 4; ++corner) {
            const int32_t source_index = first_vertex + static_cast<int32_t>(corner);
            if (source_index < 0 || static_cast<size_t>(source_index) >= vertices.size() ||
                type_ids[source_index] != type_id ||
                face_indices[source_index] != face_index) {
                UtilityFunctions::printerr("[GpuChunkSurfaceAssembler] Quad vertices do not share the same type and face metadata.");
                return false;
            }
            quad_v[corner] = vertices[source_index];
            quad_n[corner] = normals[source_index];
            quad_uv[corner] = uvs[source_index];
            quad_c[corner] = colors[source_index];
        }

        const Color quad_color = compute_face_skylight_color(
            skylight_grid,
            quad_v,
            quad_n[0],
            quad_c[0],
            chunk_origin,
            chunk_size,
            loaded_neighbor_mask,
            0.08f
        );

        for (size_t corner = 0; corner < 4; ++corner) {
            surface.vertices.push_back(quad_v[corner]);
            surface.normals.push_back(quad_n[corner]);
            surface.uvs.push_back(quad_uv[corner]);
            surface.colors.push_back(skylight_grid ? quad_color : quad_c[corner]);
        }

        for (size_t corner = 0; corner < 6; ++corner) {
            const int32_t source_index = indices[quad + corner];
            if (source_index < first_vertex || source_index >= first_vertex + 4) {
                UtilityFunctions::printerr("[GpuChunkSurfaceAssembler] Quad indices reference vertices outside their four-vertex allocation.");
                return false;
            }
            surface.indices.push_back(base_index + source_index - first_vertex);
        }
        surface.vertex_count += 4;
    }

    PureChunkData built;
    std::vector<PureSurfaceData> surfaces;
    surfaces.reserve(merged_surfaces.size());
    for (auto &entry : merged_surfaces) {
        surfaces.push_back(std::move(entry.second));
    }
    built.block_surfaces.emplace("__gpu_chunk_mesh__", std::move(surfaces));
    if (include_collision) {
        built.collision_faces = ChunkCollisionBuilder::build_collision_faces(categorized_positions);
    }
    out_result = std::move(built);
    return true;
}