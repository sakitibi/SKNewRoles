#include "chunk_categorized_converter.h"
#include "skylight/chunk_skylight_context_builder.h"
#include "../mesh/chunk_mesh_processor.h"

#include <godot_cpp/variant/char_string.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <utility>

using namespace godot;

std::unordered_map<std::string, std::vector<Vector3>> ChunkCategorizedConverter::to_native(
    const HashMap<String, Vector<Vector3>> &categorized_positions
) {
    std::unordered_map<std::string, std::vector<Vector3>> native;
    native.reserve(static_cast<std::size_t>(categorized_positions.size()));

    for (const auto &entry : categorized_positions) {
        const Vector<Vector3> &src_vec = entry.value;
        if (src_vec.is_empty()) {
            continue;
        }

        const CharString utf8 = entry.key.utf8();
        const char *raw_id = utf8.get_data();
        std::string b_id(raw_id != nullptr ? raw_id : "");

        std::vector<Vector3> dst_vec;
        dst_vec.reserve(static_cast<std::size_t>(src_vec.size()));
        for (int i = 0; i < src_vec.size(); ++i) {
            dst_vec.push_back(src_vec[i]);
        }
        native[std::move(b_id)] = std::move(dst_vec);
    }

    return native;
}

bool ChunkCategorizedConverter::has_unsupported_blocks(
    const HashMap<String, Vector<Vector3>> &categorized_positions,
    const std::unordered_map<std::string, std::vector<Vector3>> &native_categorized,
    const Vector3i &chunk_origin,
    const std::shared_ptr<SharedWorldStairSet> &world_stair_blocks,
    const std::shared_ptr<std::mutex> &stair_mutex,
    String &out_reason
) {
    out_reason = String();
    if (world_stair_blocks && !stair_mutex) {
        out_reason = "stair mutex is unavailable";
        return true;
    }

    if (ChunkSkylightContextBuilder::has_neighbor_stairs(
            categorized_positions, chunk_origin, world_stair_blocks, stair_mutex)) {
        out_reason = "neighboring stair blocks are present";
        return true;
    }

    for (const auto &entry : native_categorized) {
        if (ChunkMeshProcessor::is_stair_id(entry.first)) {
            out_reason = vformat("unsupported stair block id='%s'", String::utf8(entry.first.c_str()));
            return true;
        }
        if (ChunkMeshProcessor::is_dirt_path_id(entry.first)) {
            out_reason = vformat("unsupported dirt-path block id='%s'", String::utf8(entry.first.c_str()));
            return true;
        }
    }

    return false;
}