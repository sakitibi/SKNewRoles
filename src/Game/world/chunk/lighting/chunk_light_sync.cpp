#include "chunk_light_sync.h"
#include "../../cycle/indoor/indoor_light_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/object.hpp>
#include <algorithm>
#include <cmath>

using namespace godot;

void ChunkLightSync::sync_controller(Node *owner_node, Node *&controller_ref) {
    if (owner_node == nullptr || Engine::get_singleton()->is_editor_hint() || !owner_node->is_inside_tree()) {
        return;
    }

    if (controller_ref == nullptr && owner_node->get_parent() != nullptr) {
        controller_ref = owner_node->get_parent()->find_child("IndoorLightController", true, false);
    }

    IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(controller_ref);
    if (light_ctrl != nullptr) {
        light_ctrl->call("set_chunk_manager", owner_node);
    }
}

void ChunkLightSync::mark_dirty_chunk(
    Node *owner_node,
    Node *&controller_ref,
    const Vector2i &coord,
    float chunk_size,
    float min_height,
    float max_height
) {
    sync_controller(owner_node, controller_ref);
    IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(controller_ref);
    if (light_ctrl == nullptr) {
        return;
    }

    const int cs = std::max(1, static_cast<int>(std::floor(chunk_size)));
    const int x0 = coord.x * cs;
    const int z0 = coord.y * cs;
    const int x1 = x0 + cs - 1;
    const int z1 = z0 + cs - 1;
    const int y0 = static_cast<int>(std::floor(min_height));
    const int y1 = static_cast<int>(std::floor(max_height));

    if (light_ctrl->has_method("mark_dirty_range")) {
        light_ctrl->call("mark_dirty_range", Vector3i(x0, y0, z0), Vector3i(x1, y1, z1));
    }
}

void ChunkLightSync::mark_dirty_chunks_around(
    Node *owner_node,
    Node *&controller_ref,
    const std::vector<Vector2i> &coords,
    int radius,
    float chunk_size,
    float min_height,
    float max_height
) {
    const int r = std::max(0, radius);
    for (const Vector2i &coord : coords) {
        for (int dz = -r; dz <= r; ++dz) {
            for (int dx = -r; dx <= r; ++dx) {
                mark_dirty_chunk(
                    owner_node,
                    controller_ref,
                    Vector2i(coord.x + dx, coord.y + dz),
                    chunk_size,
                    min_height,
                    max_height
                );
            }
        }
    }
}

void ChunkLightSync::mark_dirty_world_range(
    Node *owner_node,
    Node *&controller_ref,
    const Vector3i &min_pos,
    const Vector3i &max_pos
) {
    sync_controller(owner_node, controller_ref);
    IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(controller_ref);
    if (light_ctrl != nullptr && light_ctrl->has_method("mark_dirty_range")) {
        light_ctrl->call("mark_dirty_range", min_pos, max_pos);
    }
}

void ChunkLightSync::mark_dirty_for_block_replace(
    Node *owner_node,
    Node *&controller_ref,
    const Vector3 &min_pos,
    const Vector3 &max_pos,
    float chunk_size,
    float min_height,
    float max_height
) {
    if (chunk_size <= 0.0f) {
        return;
    }

    const float min_x = std::min(min_pos.x, max_pos.x);
    const float max_x = std::max(min_pos.x, max_pos.x);
    const float min_z = std::min(min_pos.z, max_pos.z);
    const float max_z = std::max(min_pos.z, max_pos.z);

    const int min_cx = static_cast<int>(std::floor(min_x / chunk_size));
    const int max_cx = static_cast<int>(std::floor(max_x / chunk_size));
    const int min_cz = static_cast<int>(std::floor(min_z / chunk_size));
    const int max_cz = static_cast<int>(std::floor(max_z / chunk_size));

    for (int cz = min_cz; cz <= max_cz; ++cz) {
        for (int cx = min_cx; cx <= max_cx; ++cx) {
            mark_dirty_chunk(
                owner_node,
                controller_ref,
                Vector2i(cx, cz),
                chunk_size,
                min_height,
                max_height
            );
        }
    }
}

void ChunkLightSync::flush_skylight(
    Node *owner_node,
    Node *&controller_ref,
    bool force_full_rebuild
) {
    sync_controller(owner_node, controller_ref);
    IndoorLightController *light_ctrl = Object::cast_to<IndoorLightController>(controller_ref);
    if (light_ctrl == nullptr) {
        return;
    }

    if (!force_full_rebuild && light_ctrl->has_method("rebuild_skylight_dirty")) {
        light_ctrl->call("rebuild_skylight_dirty");
    } else {
        light_ctrl->rebuild_skylight();
    }
}