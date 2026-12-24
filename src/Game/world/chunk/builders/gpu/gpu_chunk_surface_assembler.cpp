#include "gpu_chunk_surface_assembler.h"
#include "../block_surface_emitter.h"
#include "../../chunk_collision_builder.h"
#include "../../../../../Blocks/block_mesh_cache.h"
#include "../../../../../Blocks/block_registry.h"

#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/ref.hpp>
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
        const Vector3 &vertex_pos,
        const Vector3 &face_normal,
        const Color &fallback_color,
        float min_brightness = 0.1f
    ) {
        if (!skylight_grid) {
            return fallback_color;
        }

        Vector3i dir = normal_to_dir(face_normal);
        Vector3 sample_point = vertex_pos - face_normal * 0.25f;
        Vector3i block_pos(
            to_grid_coord(sample_point.x),
            to_grid_coord(sample_point.y),
            to_grid_coord(sample_point.z)
        );
        Vector3i neighbor_pos = block_pos + dir;

        float sky_norm = std::clamp(skylight_grid->get_skylight_normalized(neighbor_pos), 0.0f, 1.0f);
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
    const SkylightGrid *skylight_grid
) {
    if (vertices.empty() || indices.empty() ||
        vertices.size() != normals.size() ||
        vertices.size() != uvs.size() ||
        vertices.size() != colors.size() ||
        vertices.size() != type_ids.size() ||
        vertices.size() != face_indices.size() ||
        indices.size() % 6 != 0) {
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
            type_materials[type_id][face] = BlockSurfaceEmitter::resolve_face_material(
                mesh_data,
                shader_to_material_face[face]
            );
        }
    }

    std::unordered_map<Material *, PureSurfaceData> merged_surfaces;
    for (size_t quad = 0; quad < indices.size(); quad += 6) {
        const int32_t first_vertex = indices[quad];
        if (first_vertex < 0 || static_cast<size_t>(first_vertex) >= vertices.size()) {
            return false;
        }

        const uint32_t type_id = type_ids[first_vertex];
        const uint32_t face_index = face_indices[first_vertex];
        if (type_id >= type_materials.size() || face_index >= 6) {
            return false;
        }

        Ref<Material> material = type_materials[type_id][face_index];
        if (material.is_null()) {
            material = BlockMeshCache::get_default_material();
        }
        if (material.is_null()) {
            return false;
        }

        PureSurfaceData &surface = merged_surfaces[material.ptr()];
        surface.material = material;
        const int32_t base_index = surface.vertex_count;

        const Color quad_color = compute_face_skylight_color(
            skylight_grid,
            vertices[first_vertex],
            normals[first_vertex],
            colors[first_vertex],
            0.1f
        );

        for (size_t corner = 0; corner < 4; ++corner) {
            const int32_t source_index = first_vertex + static_cast<int32_t>(corner);
            if (source_index < 0 || static_cast<size_t>(source_index) >= vertices.size() ||
                type_ids[source_index] != type_id ||
                face_indices[source_index] != face_index) {
                return false;
            }
            surface.vertices.push_back(vertices[source_index]);
            surface.normals.push_back(normals[source_index]);
            surface.uvs.push_back(uvs[source_index]);
            surface.colors.push_back(skylight_grid ? quad_color : colors[source_index]);
        }

        for (size_t corner = 0; corner < 6; ++corner) {
            const int32_t source_index = indices[quad + corner];
            if (source_index < first_vertex || source_index >= first_vertex + 4) {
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
    built.collision_faces = ChunkCollisionBuilder::build_collision_faces(categorized_positions);
    out_result = std::move(built);
    return true;
}