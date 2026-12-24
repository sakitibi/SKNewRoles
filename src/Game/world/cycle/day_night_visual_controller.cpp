#include "day_night_visual_controller.h"

#include <algorithm>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/light3d.hpp>
#include <godot_cpp/classes/procedural_sky_material.hpp>
#include <godot_cpp/classes/sky.hpp>
#include <godot_cpp/variant/vector3.hpp>

using namespace godot;

void DayNightVisualController::set_world_environment_path(const NodePath &path) {
	_world_environment_path = path;
}

NodePath DayNightVisualController::get_world_environment_path() const {
	return _world_environment_path;
}

void DayNightVisualController::set_directional_light_path(const NodePath &path) {
	_directional_light_path = path;
}

NodePath DayNightVisualController::get_directional_light_path() const {
	return _directional_light_path;
}

WorldEnvironment *DayNightVisualController::_resolve_world_environment(const Node *owner) const {
	if (owner == nullptr) {
		return nullptr;
	}
	if (!_world_environment_path.is_empty()) {
		Node *n = owner->get_node_or_null(_world_environment_path);
		WorldEnvironment *we = Object::cast_to<WorldEnvironment>(n);
		if (we != nullptr) {
			return we;
		}
	}
	Node *parent = owner->get_parent();
	if (parent != nullptr) {
		return Object::cast_to<WorldEnvironment>(parent->find_child("WorldEnvironment", true, false));
	}
	return nullptr;
}

DirectionalLight3D *DayNightVisualController::_resolve_directional_light(const Node *owner) const {
	if (owner == nullptr) {
		return nullptr;
	}
	if (!_directional_light_path.is_empty()) {
		Node *n = owner->get_node_or_null(_directional_light_path);
		DirectionalLight3D *dl = Object::cast_to<DirectionalLight3D>(n);
		if (dl != nullptr) {
			return dl;
		}
	}
	Node *parent = owner->get_parent();
	if (parent != nullptr) {
		return Object::cast_to<DirectionalLight3D>(parent->find_child("DirectionalLight3D", true, false));
	}
	return nullptr;
}

void DayNightVisualController::apply(const Node *owner, const DayNightCycleState &state) const {
	float t = static_cast<float>(std::clamp(state.get_phase_progress(), 0.0, 1.0));

	float blend_to_night = 0.0f;
	if (state.get_phase() == DayNightCycleState::PHASE_DAY) {
		blend_to_night = (t > 0.8f) ? std::clamp((t - 0.8f) / 0.2f, 0.0f, 1.0f) : 0.0f;
	} else {
		float blend_to_day = (t > 0.8f) ? std::clamp((t - 0.8f) / 0.2f, 0.0f, 1.0f) : 0.0f;
		blend_to_night = 1.0f - blend_to_day;
	}

	Color sky_top = _day_sky_top.lerp(_night_sky_top, blend_to_night);
	Color sky_horizon = _day_sky_horizon.lerp(_night_sky_horizon, blend_to_night);
	Color light_col = _day_light_color.lerp(_night_light_color, blend_to_night);
	float light_energy = _day_light_energy + (_night_light_energy - _day_light_energy) * blend_to_night;
	float ambient_energy = _day_ambient_energy + (_night_ambient_energy - _day_ambient_energy) * blend_to_night;

	WorldEnvironment *we = _resolve_world_environment(owner);
	if (we != nullptr) {
		Ref<Environment> env = we->get_environment();
		if (env.is_valid()) {
			env->set_ambient_light_energy(ambient_energy);

			Ref<Sky> sky = env->get_sky();
			if (sky.is_valid()) {
				Ref<ProceduralSkyMaterial> psm = sky->get_material();
				if (psm.is_valid()) {
					psm->set_sky_top_color(sky_top);
					psm->set_sky_horizon_color(sky_horizon);
				}
			}
		}
	}

	DirectionalLight3D *dl = _resolve_directional_light(owner);
	if (dl != nullptr) {
		dl->set_color(light_col);
		dl->set_param(Light3D::PARAM_ENERGY, light_energy);

		float pitch_deg = -75.0f + blend_to_night * 55.0f;
		dl->set_rotation_degrees(Vector3(pitch_deg, -30.0f, 0.0f));
	}
}