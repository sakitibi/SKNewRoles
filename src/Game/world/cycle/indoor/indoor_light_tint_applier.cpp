#include "indoor_light_tint_applier.h"
#include "../day_night_cycle_state.h"

#include <algorithm>
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/light3d.hpp>

using namespace godot;

float IndoorLightTintApplier::compute_time_of_day_factor(
	const Node *owner,
	const NodePath &day_night_manager_path,
	float night_ambient_factor
) {
	if (owner == nullptr || day_night_manager_path.is_empty() || !owner->is_inside_tree()) {
		return 1.0f;
	}
	Node *dn = owner->get_node_or_null(day_night_manager_path);
	if (dn == nullptr) {
		return 1.0f;
	}

	const int phase = dn->get("phase");
	const float progress = static_cast<float>(static_cast<double>(dn->call("get_phase_progress")));

	if (phase == DayNightCycleState::PHASE_DAY) {
		const float to_night = (progress > 0.8f) ? std::clamp((progress - 0.8f) / 0.2f, 0.0f, 1.0f) : 0.0f;
		return 1.0f + (night_ambient_factor - 1.0f) * to_night;
	} else {
		const float to_day = (progress > 0.8f) ? std::clamp((progress - 0.8f) / 0.2f, 0.0f, 1.0f) : 0.0f;
		return night_ambient_factor + (1.0f - night_ambient_factor) * to_day;
	}
}

void IndoorLightTintApplier::apply_tint_to_node(
	Node *target,
	float normalized_light,
	const Color &base_color
) {
	if (target == nullptr) {
		return;
	}
	const Color tinted(
		base_color.r * normalized_light,
		base_color.g * normalized_light,
		base_color.b * normalized_light,
		base_color.a
	);

	Light3D *light3d = Object::cast_to<Light3D>(target);
	if (light3d != nullptr) {
		light3d->set_color(tinted);
		return;
	}

	CanvasItem *canvas_item = Object::cast_to<CanvasItem>(target);
	if (canvas_item != nullptr) {
		canvas_item->set_modulate(tinted);
	}
}