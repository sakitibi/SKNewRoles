#include "indoor_light_debug_logger.h"

#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void IndoorLightDebugLogger::log_ceiling_light_at_world_pos(
	const SkylightGrid &grid,
	const Vector3 &world_pos,
	const Vector3i &block_pos,
	int below_level,
	bool below_opaque,
	int ceil_level,
	bool ceil_opaque
) {
	const Vector3i ceiling_pos = block_pos + Vector3i(0, 1, 0);
	const int below_sky = grid.get_skylight_level(block_pos);
	const int ceil_sky = grid.get_skylight_level(ceiling_pos);

	UtilityFunctions::print(vformat(
		"[CeilingLightCheck] world=%s | below=%s (sky=%d, lvl=%d, opaque=%s) | above/ceiling=%s (sky=%d, lvl=%d, opaque=%s)",
		world_pos,
		block_pos,
		below_sky,
		below_level,
		below_opaque ? "true" : "false",
		ceiling_pos,
		ceil_sky,
		ceil_level,
		ceil_opaque ? "true" : "false"
	));
}

void IndoorLightDebugLogger::debug_log_at_world_pos(
	bool enabled,
	const SkylightGrid &grid,
	const Vector3 &world_pos,
	const Vector3i &block_pos,
	float tod_factor,
	int level,
	float norm_light
) {
	if (!enabled) {
		return;
	}
	const int sky_level = grid.get_skylight_level(block_pos);

	UtilityFunctions::print(vformat(
		"[SkylightDebug] world=%s block=%s sky=%d tod=%.3f level=%d norm=%.3f",
		world_pos,
		block_pos,
		sky_level,
		tod_factor,
		level,
		norm_light
	));
}