#include "chunk_collision_builder.h"
#include "block_collision_shape.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

using namespace godot;

namespace {
    // 座標を 64-bit キーにパック
    inline int64_t pack_coord_key(int x, int y, int z) {
        const uint64_t ux = static_cast<uint64_t>(static_cast<int64_t>(x)) & 0x1FFFFFULL;
        const uint64_t uy = static_cast<uint64_t>(static_cast<int64_t>(y)) & 0x1FFFFFULL;
        const uint64_t uz = static_cast<uint64_t>(static_cast<int64_t>(z)) & 0x1FFFFFULL;
        return static_cast<int64_t>(ux | (uy << 21) | (uz << 42));
    }

    struct PackedKeyHash {
        std::size_t operator()(int64_t key) const noexcept {
            uint64_t k = static_cast<uint64_t>(key);
            k ^= k >> 33;
            k *= 0xff51afd7ed558ccdULL;
            k ^= k >> 33;
            k *= 0xc4ceb9fe1a85ec53ULL;
            k ^= k >> 33;
            return static_cast<std::size_t>(k);
        }
    };

    inline int round_to_int(float v) {
        return static_cast<int>(std::lround(v));
    }
}

PackedVector3Array ChunkCollisionBuilder::build_collision_faces(
    const HashMap<String, Vector<Vector3>> &categorized_positions
) {
    using Clock =  std::chrono::high_resolution_clock;
    using Ms = std::chrono::milliseconds;

    const auto total_start = Clock::now();

    struct PlacedBlock {
        Vector3 pos;
        int gx;
        int gy;
        int gz;
        BlockShapeKind shape;
        bool full_occluder;
    };

    const auto step1_start = Clock::now();

    size_t total_positions_count = 0;
    for (const auto &E : categorized_positions) {
        total_positions_count += static_cast<size_t>(E.value.size());
    }

    std::vector<PlacedBlock> all_blocks;
    all_blocks.reserve(total_positions_count);

    std::unordered_set<int64_t, PackedKeyHash> full_occluders;
    full_occluders.reserve(total_positions_count);

    for (const auto &E : categorized_positions) {
        const CharString utf8 = E.key.utf8();
        const char *raw_id = utf8.get_data();
        std::string b_id(raw_id != nullptr ? raw_id : "");

        const BlockShapeKind shape = BlockCollisionShape::detect_shape_kind(b_id);
        const bool is_occluder = BlockCollisionShape::is_full_occluder(shape);
        const Vector<Vector3> &godot_vec = E.value;
        const int vec_size = godot_vec.size();

        for (int i = 0; i < vec_size; ++i) {
            const Vector3 &pos = godot_vec[i];
            const int gx = round_to_int(pos.x);
            const int gy = round_to_int(pos.y);
            const int gz = round_to_int(pos.z);

            all_blocks.push_back(PlacedBlock{ pos, gx, gy, gz, shape, is_occluder });

            if (is_occluder) {
                full_occluders.insert(pack_coord_key(gx, gy, gz));
            }
        }
    }

    const auto step1_end = Clock::now();

    const auto step2_start = Clock::now();

    std::vector<size_t> visible_indices;
    visible_indices.reserve(all_blocks.size());

    const auto end_it = full_occluders.end();
    for (size_t i = 0; i < all_blocks.size(); ++i) {
        const PlacedBlock &block = all_blocks[i];
        if (!block.full_occluder) {
            visible_indices.push_back(i);
            continue;
        }

        const int gx = block.gx;
        const int gy = block.gy;
        const int gz = block.gz;

        const bool surrounded =
            (full_occluders.find(pack_coord_key(gx + 1, gy, gz)) != end_it) &&
            (full_occluders.find(pack_coord_key(gx - 1, gy, gz)) != end_it) &&
            (full_occluders.find(pack_coord_key(gx, gy + 1, gz)) != end_it) &&
            (full_occluders.find(pack_coord_key(gx, gy - 1, gz)) != end_it) &&
            (full_occluders.find(pack_coord_key(gx, gy, gz + 1)) != end_it) &&
            (full_occluders.find(pack_coord_key(gx, gy, gz - 1)) != end_it);

        if (!surrounded) {
            visible_indices.push_back(i);
        }
    }

    const auto step2_end = Clock::now();

    const auto step3_start = Clock::now();

    std::vector<Vector3> native_collision_faces;
    native_collision_faces.reserve(visible_indices.size() * 36);

    for (size_t idx : visible_indices) {
        const PlacedBlock &block = all_blocks[idx];
        const Vector3 block_center(block.pos.x + 0.5f, block.pos.y + 0.5f, block.pos.z + 0.5f);
        const std::vector<SubBox> sub_boxes = BlockCollisionShape::get_sub_boxes(block.shape);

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