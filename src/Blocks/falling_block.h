#pragma once

#include <godot_cpp/classes/rigid_body3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace godot {
    class SNR2FallingBlock : public RigidBody3D {
        GDCLASS(SNR2FallingBlock, RigidBody3D)

    private:
        MeshInstance3D *mesh_instance = nullptr;
        CollisionShape3D *collision_shape = nullptr;

        bool is_landed = false;
        float land_check_timer = 0.0f;

        PackedStringArray block_types;

        String get_primary_block_type() const;

    protected:
        static void _bind_methods();
        void _notification(int p_what);

    public:
        SNR2FallingBlock();
        ~SNR2FallingBlock() override = default;

        void _ready() override;
        void _physics_process(double delta) override;

        void on_landed();
        void reset_falling_state();

        void set_block_type(const String &p_type);
        String get_block_type() const;

        void set_block_types(const PackedStringArray &p_types);
        PackedStringArray get_block_types() const;

        void add_block_type(const String &p_type);
        void remove_block_type(const String &p_type);
        bool has_block_type(const String &p_type) const;
    };
}