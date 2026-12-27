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
    using Clock = std::chrono::high_resolution_clock;
    using Ms = std::chrono::milliseconds;

    const auto total_start = Clock::now();

    struct PlacedBlock {
        Vector3 pos;
        Vector3i grid_pos;
        BlockShapeKind shape;
        bool full_occluder;
    };

    // 1. all_blocks 構築
    const auto step1_start = Clock::now();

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
        bool is_occluder = BlockCollisionShape::is_full_occluder(shape);
        const Vector<Vector3> &godot_vec = E.value;

        for (int i = 0; i < godot_vec.size(); ++i) {
            const Vector3 &pos = godot_vec[i];
            Vector3i grid_pos = to_grid_pos(pos);
            all_blocks.push_back({ pos, grid_pos, shape, is_occluder });

            if (is_occluder) {
                full_occluders.insert(grid_pos);
            }
        }
    }

    const auto step1_end = Clock::now();

    // 2. 6方向遮蔽判定
    const auto step2_start = Clock::now();

    std::vector<uint8_t> emit_mask(all_blocks.size(), 1u);
    for (size_t i = 0; i < all_blocks.size(); ++i) {
        const PlacedBlock &block = all_blocks[i];
        if (!block.full_occluder) {
            continue;
        }

        const Vector3i &grid_pos = block.grid_pos;
        bool is_fully_surrounded =
            (full_occluders.find(grid_pos + Vector3i(1, 0, 0)) != full_occluders.end()) &&
            (full_occluders.find(grid_pos + Vector3i(-1, 0, 0)) != full_occluders.end()) &&
            (full_occluders.find(grid_pos + Vector3i(0, 1, 0)) != full_occluders.end()) &&
            (full_occluders.find(grid_pos + Vector3i(0, -1, 0)) != full_occluders.end()) &&
            (full_occluders.find(grid_pos + Vector3i(0, 0, 1)) != full_occluders.end()) &&
            (full_occluders.find(grid_pos + Vector3i(0, 0, -1)) != full_occluders.end());

        if (is_fully_surrounded) {
            emit_mask[i] = 0u;
        }
    }

    const auto step2_end = Clock::now();

    // 3. append_sub_box_faces ＋ PackedVector3Array 書き込み
    const auto step3_start = Clock::now();

    std::vector<Vector3> native_collision_faces;
    native_collision_faces.reserve(all_blocks.size() * 72);

    for (size_t i = 0; i < all_blocks.size(); ++i) {
        if (emit_mask[i] == 0u) {
            continue;
        }

        const PlacedBlock &block = all_blocks[i];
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

    const auto step3_end = Clock::now();

    const auto total_ms = std::chrono::duration_cast<Ms>(step3_end - total_start).count();
    const auto build_ms = std::chrono::duration_cast<Ms>(step1_end - step1_start).count();
    const auto cull_ms = std::chrono::duration_cast<Ms>(step2_end - step2_start).count();
    const auto faces_ms = std::chrono::duration_cast<Ms>(step3_end - step3_start).count();

    UtilityFunctions::print(vformat(
        "[ChunkCollisionBuilder] build_collision_faces time: %d ms (all_blocks: %d ms, 6dir_cull: %d ms, faces_write: %d ms, blocks: %d, vertices: %d)",
        static_cast<int>(total_ms),
        static_cast<int>(build_ms),
        static_cast<int>(cull_ms),
        static_cast<int>(faces_ms),
        static_cast<int>(all_blocks.size()),
        static_cast<int>(native_collision_faces.size())
    ));

    return collision_faces;
}