#include "player_movement.h"
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;

bool PlayerMovement::try_step_up(CharacterBody3D *body, const Vector3 &horizontal_vel, float delta, float max_step_height) {
    if (!body || max_step_height <= 0.0f) return false;
    if (!body->is_on_floor()) return false;

    Vector3 horiz_dir = Vector3(horizontal_vel.x, 0.0f, horizontal_vel.z);
    if (horiz_dir.length_squared() < 0.0001f) return false;

    int slide_count = body->get_slide_collision_count();
    if (slide_count <= 0) return false;

    bool hit_step_wall = false;
    for (int i = 0; i < slide_count; ++i) {
        Ref<KinematicCollision3D> col = body->get_slide_collision(i);
        if (!col.is_valid()) continue;

        Vector3 normal = col->get_normal();
        if (Math::abs(normal.y) < 0.25f) {
            Vector3 horiz_normal = Vector3(normal.x, 0.0f, normal.z);
            if (horiz_normal.length_squared() > 0.0001f) {
                horiz_normal.normalize();
                Vector3 move_norm = horiz_dir.normalized();
                if (move_norm.dot(horiz_normal) < -0.2f) {
                    hit_step_wall = true;
                    break;
                }
            }
        }
    }

    if (!hit_step_wall) return false;

    Transform3D start_xform = body->get_global_transform();
    Vector3 up_motion(0.0f, max_step_height, 0.0f);

    if (body->test_move(start_xform, up_motion)) {
        return false;
    }

    Transform3D raised_xform = start_xform.translated(up_motion);
    Vector3 step_horiz_motion = horiz_dir * static_cast<float>(delta);

    if (body->test_move(raised_xform, step_horiz_motion)) {
        return false;
    }

    body->set_global_transform(raised_xform.translated(step_horiz_motion));
    return true;
}

void PlayerMovement::process_physics(
    CharacterBody3D *body,
    Input *input,
    FallDamageComponent *fall_damage_comp,
    HungerComponent *hunger_comp,
    float delta,
    float gravity,
    float speed,
    float jump_velocity,
    bool is_spectator,
    float max_step_height
) {
    if (!body || !input || is_spectator) return;

    Vector3 velocity = body->get_velocity();

    if (!body->is_on_floor()) {
        velocity.y -= gravity * static_cast<float>(delta);
    }

    if (fall_damage_comp) {
        fall_damage_comp->process_fall_damage(body);
    }

    bool is_jump_pressed = input->is_key_pressed(KEY_SPACE) || input->is_action_pressed("ui_accept");
    if (is_jump_pressed && body->is_on_floor()) {
        velocity.y = jump_velocity;
        if (hunger_comp) {
            hunger_comp->consume_hunger(1);
        }
    }

    Vector2 input_dir = Vector2(0, 0);
    if (input->is_key_pressed(KEY_D) || input->is_action_pressed("ui_right")) input_dir.x += 1.0f;
    if (input->is_key_pressed(KEY_A) || input->is_action_pressed("ui_left")) input_dir.x -= 1.0f;
    if (input->is_key_pressed(KEY_S) || input->is_action_pressed("ui_down")) input_dir.y += 1.0f;
    if (input->is_key_pressed(KEY_W) || input->is_action_pressed("ui_up")) input_dir.y -= 1.0f;

    if (input_dir.length_squared() > 0.0f) {
        input_dir = input_dir.normalized();
        Basis basis = body->get_global_transform().basis;
        Vector3 forward = -basis.get_column(2);
        Vector3 right = basis.get_column(0);

        forward.y = 0.0f;
        right.y = 0.0f;
        forward.normalize();
        right.normalize();

        Vector3 direction = (forward * -input_dir.y + right * input_dir.x).normalized();
        velocity.x = direction.x * speed;
        velocity.z = direction.z * speed;
    } else {
        velocity.x = 0.0f;
        velocity.z = 0.0f;
    }

    body->set_velocity(velocity);
    body->move_and_slide();

    if (try_step_up(body, velocity, delta, max_step_height)) {
        body->move_and_collide(Vector3(0.0f, -0.05f, 0.0f));
    }
}