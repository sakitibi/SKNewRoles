#include "chunk_collision_builder.h"
#include "block_collision_shape.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <chrono>
#include <cmath>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

using namespace godot;

namespace {
    struct CollisionVector3iHash {
        std::size_t operator()(const Vector3i &v) const {
            std::size_t h1 = std::hash<int>()(v.x);
            std::size_t h2 = std::hash<int>()(v.y);
            std::size_t h3 = std::hash<int>()(v.z);
            return h1 ^ (h2 << 1) ^ (h3 << 2);
        }
    };

    inline Vector3i to_grid_pos(const Vector3 &v) {
        return Vector3i(
            static_cast<int>(std::round(v.x)),
            static_cast<int>(std::round(v.y)),
            static_cast<int>(std::round(v.z))
        );
    }
}

PackedVector3Array ChunkCollisionBuilder::build_collision_faces(
    const HashMap<String, Vector<Vector3>> &categorized_positions
) {
    const auto start_time = std::chrono::high_resolution_clock::now();

    struct PlacedBlock {
        Vector3 pos;
        BlockShapeKind shape;
    };

    std::vector<PlacedBlock> all_blocks;
    std::unordered_set<Vector3i, CollisionVector3iHash> full_occluders;

    size_t total_positions_count = 0;
    for (const auto &E : categorized_positions) {
        total_positions_count += static_cast<size_t>(E.value.size());
    }

    all_blocks.reserve(total_positions_count);
    full_occluders.reserve(total_positions_count);

    for (const auto &E : categorized_positions) {
        std::string b_id(E.key.utf8().get_data());
        BlockShapeKind shape = BlockCollisionShape::detect_shape_kind(b_id);
        const Vector<Vector3> &godot_vec = E.value;

        for (int i = 0; i < godot_vec.size(); ++i) {
            const Vector3 &pos = godot_vec[i];
            all_blocks.push_back({ pos, shape });

            if (BlockCollisionShape::is_full_occluder(shape)) {
                full_occluders.insert(to_grid_pos(pos));
            }
        }
    }

    std::vector<Vector3> native_collision_faces;
    native_collision_faces.reserve(all_blocks.size() * 72);

    for (const PlacedBlock &block : all_blocks) {
        Vector3i grid_pos = to_grid_pos(block.pos);

        if (BlockCollisionShape::is_full_occluder(block.shape)) {
            bool is_fully_surrounded =
                (full_occluders.find(grid_pos + Vector3i(1, 0, 0)) != full_occluders.end()) &&
                (full_occluders.find(grid_pos + Vector3i(-1, 0, 0)) != full_occluders.end()) &&
                (full_occluders.find(grid_pos + Vector3i(0, 1, 0)) != full_occluders.end()) &&
                (full_occluders.find(grid_pos + Vector3i(0, -1, 0)) != full_occluders.end()) &&
                (full_occluders.find(grid_pos + Vector3i(0, 0, 1)) != full_occluders.end()) &&
                (full_occluders.find(grid_pos + Vector3i(0, 0, -1)) != full_occluders.end());

            if (is_fully_surrounded) {
                continue;
            }
        }

        Vector3 block_center(block.pos.x + 0.5f, block.pos.y + 0.5f, block.pos.z + 0.5f);
        std::vector<SubBox> sub_boxes = BlockCollisionShape::get_sub_boxes(block.shape);

        for (const SubBox &box : sub_boxes) {
            BlockCollisionShape::append_sub_box_faces(box, block_center, native_collision_faces);
        }
    }

    PackedVector3Array collision_faces;
    collision_faces.resize(static_cast<int>(native_collision_faces.size()));
    if (!native_collision_faces.empty()) {
        std::memcpy(
            collision_faces.ptrw(),
            native_collision_faces.data(),
            native_collision_faces.size() * sizeof(Vector3)
        );
    }

    const auto end_time = std::chrono::high_resolution_clock::now();
    const auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    UtilityFunctions::print(vformat(
        "[ChunkCollisionBuilder] build_collision_faces time: %d ms (blocks: %d, vertices: %d)",
        static_cast<int>(duration_ms),
        static_cast<int>(all_blocks.size()),
        static_cast<int>(native_collision_faces.size())
    ));

    return collision_faces;
}