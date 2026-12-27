#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <vector>

namespace godot {
    class ChunkLightSync {
        public:
            static void sync_controller(Node *owner_node, Node *&controller_ref);

            static void mark_dirty_chunk(
                Node *owner_node,
                Node *&controller_ref,
                const Vector2i &coord,
                float chunk_size,
                float min_height,
                float max_height
            );

            static void mark_dirty_chunks_around(
                Node *owner_node,
                Node *&controller_ref,
                const std::vector<Vector2i> &coords,
                int radius,
                float chunk_size,
                float min_height,
                float max_height
            );

            static void mark_dirty_world_range(
                Node *owner_node,
                Node *&controller_ref,
                const Vector3i &min_pos,
                const Vector3i &max_pos
            );

            static void mark_dirty_for_block_replace(
                Node *owner_node,
                Node *&controller_ref,
                const Vector3 &min_pos,
                const Vector3 &max_pos,
                float chunk_size,
                float min_height,
                float max_height
            );

            static void flush_skylight(
                Node *owner_node,
                Node *&controller_ref,
                bool force_full_rebuild
            );
    };
}