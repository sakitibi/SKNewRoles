#include "falling_block.h"
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/box_shape3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void SNR2FallingBlock::_bind_methods() {
    ADD_SIGNAL(MethodInfo("block_landed",
        PropertyInfo(Variant::VECTOR3, "position"),
        PropertyInfo(Variant::STRING, "block_type")));

    ClassDB::bind_method(D_METHOD("set_block_type", "p_type"), &SNR2FallingBlock::set_block_type);
    ClassDB::bind_method(D_METHOD("get_block_type"), &SNR2FallingBlock::get_block_type);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "block_type"), "set_block_type", "get_block_type");

    ClassDB::bind_method(D_METHOD("set_block_types", "p_types"), &SNR2FallingBlock::set_block_types);
    ClassDB::bind_method(D_METHOD("get_block_types"), &SNR2FallingBlock::get_block_types);
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "block_types"), "set_block_types", "get_block_types");

    ClassDB::bind_method(D_METHOD("add_block_type", "p_type"), &SNR2FallingBlock::add_block_type);
    ClassDB::bind_method(D_METHOD("remove_block_type", "p_type"), &SNR2FallingBlock::remove_block_type);
    ClassDB::bind_method(D_METHOD("has_block_type", "p_type"), &SNR2FallingBlock::has_block_type);
    ClassDB::bind_method(D_METHOD("reset_falling_state"), &SNR2FallingBlock::reset_falling_state);
}

SNR2FallingBlock::SNR2FallingBlock() {
    set_lock_rotation_enabled(true);
    block_types.push_back("sand");
    block_types.push_back("gravel");
}

void SNR2FallingBlock::_notification(int p_what) {
    if (p_what == NOTIFICATION_PREDELETE) {
        mesh_instance = nullptr;
        collision_shape = nullptr;
    }
}

void SNR2FallingBlock::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    collision_shape = Object::cast_to<CollisionShape3D>(get_node_or_null("CollisionShape3D"));
    if (collision_shape == nullptr) {
        collision_shape = memnew(CollisionShape3D);
        collision_shape->set_name("CollisionShape3D");

        Ref<BoxShape3D> box_shape;
        box_shape.instantiate();
        box_shape->set_size(Vector3(1.0f, 1.0f, 1.0f));
        collision_shape->set_shape(box_shape);

        add_child(collision_shape);
    }

    bool has_mesh_child = false;
    for (int i = 0; i < get_child_count(); ++i) {
        MeshInstance3D *existing_mesh = Object::cast_to<MeshInstance3D>(get_child(i));
        if (existing_mesh != nullptr) {
            mesh_instance = existing_mesh;
            has_mesh_child = true;
            break;
        }
    }

    if (!has_mesh_child) {
        mesh_instance = memnew(MeshInstance3D);
        mesh_instance->set_name("MeshInstance3D");

        Ref<BoxMesh> box_mesh;
        box_mesh.instantiate();
        box_mesh->set_size(Vector3(1.0f, 1.0f, 1.0f));
        mesh_instance->set_mesh(box_mesh);

        add_child(mesh_instance);
    }

    set_max_contacts_reported(4);
    set_contact_monitor(true);
}

void SNR2FallingBlock::_physics_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint() || is_landed) {
        return;
    }

    Vector3 vel = get_linear_velocity();

    if (Math::abs(vel.y) < 0.1f && get_colliding_bodies().size() > 0) {
        land_check_timer += static_cast<float>(delta);

        if (land_check_timer > 0.03f) {
            on_landed();
        }
    } else {
        land_check_timer = 0.0f;
    }
}

void SNR2FallingBlock::on_landed() {
    if (is_landed) return;
    is_landed = true;

    set_freeze_enabled(true);
    set_physics_process(false);

    Vector3 pos = get_global_position();
    pos.x = Math::floor(pos.x) + 0.5f;
    pos.y = Math::floor(pos.y + 0.5f) + 0.5f;
    pos.z = Math::floor(pos.z) + 0.5f;

    set_global_position(pos);

    String primary_type = get_primary_block_type();
    String types_joined = String(", ").join(block_types);
    UtilityFunctions::print(
        vformat("[FallingBlock] Landing completion coordinates (%s) [types: %s]: ", primary_type, types_joined),
        pos
    );

    emit_signal("block_landed", pos, primary_type);
}

void SNR2FallingBlock::reset_falling_state() {
    is_landed = false;
    land_check_timer = 0.0f;
    set_freeze_enabled(false);
    set_linear_velocity(Vector3());
    set_angular_velocity(Vector3());
    set_physics_process(true);
}

String SNR2FallingBlock::get_primary_block_type() const {
    return block_types.size() > 0 ? block_types[0] : String("");
}

void SNR2FallingBlock::set_block_type(const String &p_type) {
    block_types.clear();
    if (!p_type.is_empty()) {
        block_types.push_back(p_type);
    }
}

String SNR2FallingBlock::get_block_type() const {
    return get_primary_block_type();
}

void SNR2FallingBlock::set_block_types(const PackedStringArray &p_types) {
    block_types = p_types;
}

PackedStringArray SNR2FallingBlock::get_block_types() const {
    return block_types;
}

void SNR2FallingBlock::add_block_type(const String &p_type) {
    if (!p_type.is_empty() && !has_block_type(p_type)) {
        block_types.push_back(p_type);
    }
}

void SNR2FallingBlock::remove_block_type(const String &p_type) {
    int idx = block_types.find(p_type);
    if (idx >= 0) {
        block_types.remove_at(idx);
    }
}

bool SNR2FallingBlock::has_block_type(const String &p_type) const {
    return block_types.find(p_type) >= 0;
}