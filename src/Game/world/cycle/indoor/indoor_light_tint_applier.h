#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
	class IndoorLightTintApplier {
		public:
			static float compute_time_of_day_factor(
				const Node *owner,
				const NodePath &day_night_manager_path,
				float night_ambient_factor
			);

			static void apply_tint_to_node(
				Node *target,
				float normalized_light,
				const Color &base_color = Color(1.0f, 1.0f, 1.0f, 1.0f)
			);
	};
}