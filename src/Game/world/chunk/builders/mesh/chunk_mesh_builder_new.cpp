#include "chunk_mesh_builder_new.h"
#include "chunk_mesh_processor.h"
#include "../../collision/chunk_collision_builder.h"
#include "../../mesh/mesh_process_timer.h"
#include <unordered_map>
#include <vector>
#include <string>

using namespace godot;

PureChunkData ChunkMeshBuilderNew::build_chunk_data_async(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const StairCoordSet &extra_stair_blocks,
    const Vector3i &chunk_origin,
    int chunk_size,
    const std::vector<Vector3i> &neighbor_opaque_positions,
    uint8_t loaded_neighbor_mask,
    bool include_collision
) {
    MeshProcessTimer conversion_timer("[ChunkMeshBuilderNew] block data conversion");
    std::unordered_map<std::string, std::vector<Vector3>> native_categorized;
    native_categorized.reserve(categorized_positions.size());

    for (const auto &E : categorized_positions) {
        std::string b_id = std::string(E.key.utf8().get_data());
        const Vector<Vector3> &godot_pos_vec = E.value;
        std::vector<Vector3> pos_vec;
        pos_vec.reserve(godot_pos_vec.size());
        for (int i = 0; i < godot_pos_vec.size(); ++i) {
            pos_vec.push_back(godot_pos_vec[i]);
        }
        if (!pos_vec.empty()) {
            native_categorized[b_id] = std::move(pos_vec);
        }
    }
    conversion_timer.finish();

    PureChunkData result = ChunkMeshProcessor::process_chunk(
        native_categorized, extra_stair_blocks, chunk_origin, chunk_size, neighbor_opaque_positions, loaded_neighbor_mask);
    if (include_collision) {
        result.collision_faces = ChunkCollisionBuilder::build_collision_faces(categorized_positions);
    }

    return result;
}