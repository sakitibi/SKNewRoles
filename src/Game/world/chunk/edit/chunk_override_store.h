#pragma once

#include "chunk_range_replacer.h"
#include "../lighting/chunk_light_sync.h"
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <functional>

namespace godot {
    class ChunkOverrideStore {
        public:
            using RebuildRequestFn = std::function<void(const Vector2i &)>;

            static void apply_overrides_to_chunk(
                const Vector2i &coord,
                HashMap<Vector2i, HashMap<Vector3, String>> &persistent_block_overrides,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map
            );

            static void replace_range(
                Node *owner_node,
                Node *&light_controller_ref,
                HashMap<Vector2i, Node3D *> &loaded_chunks,
                HashMap<Vector2i, HashMap<Vector3, String>> &persistent_block_overrides,
                HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map,
                const Vector3 &min_pos,
                const Vector3 &max_pos,
                const String &target_block,
                float chunk_size,
                float min_height,
                float max_height,
                const RebuildRequestFn &request_rebuild
            );
    };
}