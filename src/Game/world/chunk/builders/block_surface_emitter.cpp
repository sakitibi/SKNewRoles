#include "block_surface_emitter.h"
#include "greedy_slice_collector.h"
#include "stair_surface_emitter.h"
#include "stair_mesh_builder.h"
#include "chunk_mesh_processor.h"
#include "native_surface_layout.h"
#include "../block_collision_shape.h"
#include "../../../../Blocks/block_mesh_cache.h"

using namespace godot;

String BlockSurfaceEmitter::resolve_scene_path(
    const std::string &block_id,
    const HashMap<String, String> &registry_map
) {
    const std::string base_id = native_lighting::strip_block_states(block_id);
    const std::string lookup_std = native_lighting::strip_minecraft_prefix(base_id);

    const String godot_block_id = String::utf8(base_id.c_str());
    const String lookup_id = String::utf8(lookup_std.c_str());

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

template <typename HashT>
std::vector<PureSurfaceData> BlockSurfaceEmitter::build_block_surfaces(
    const std::string &block_id,
    const std::vector<Vector3> &positions,
    const HashMap<String, String> &registry_map,
    const std::unordered_set<Vector3i, HashT> &occupied_blocks,
    const std::unordered_set<Vector3i, HashT> &dirt_path_blocks,
    const std::unordered_set<Vector3i, HashT> &stair_blocks,
    const SkylightGrid *skylight_grid,
    const Vector3i &chunk_origin,
    int chunk_size,
    uint8_t loaded_neighbor_mask
) {
    std::vector<PureSurfaceData> surfaces_list;
    if (positions.empty()) {
        return surfaces_list;
    }

    const String scene_path = resolve_scene_path(block_id, registry_map);
    const BlockShapeKind shape_kind = BlockCollisionShape::detect_shape_kind(block_id);
    const bool is_stair = StairMeshBuilder::is_stair_shape(shape_kind);
    const bool is_dirt_path = native_lighting::is_dirt_path_id(block_id);
    const float height = is_dirt_path ? 0.938f : 1.0f;

    const BlockMeshData mesh_data = BlockMeshCache::get_block_mesh_data(scene_path);
    std::unordered_map<Material*, PureSurfaceData> surface_map;

    if (is_stair) {
        StairSurfaceEmitter::emit_surfaces(
            surface_map,
            mesh_data,
            shape_kind,
            positions,
            chunk_origin,
            skylight_grid,
            chunk_size,
            loaded_neighbor_mask
        );
    } else {
        GreedySliceCollector::emit_surfaces(
            surface_map,
            mesh_data,
            positions,
            chunk_origin,
            height,
            occupied_blocks,
            dirt_path_blocks,
            stair_blocks,
            skylight_grid,
            chunk_size,
            loaded_neighbor_mask
        );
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
    const Vector3i &,
    int,
    uint8_t,
    const Vector3i &chunk_origin
);