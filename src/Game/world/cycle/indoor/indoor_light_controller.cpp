#include "indoor_light_controller.h"
#include "indoor_light_world_helper.h"
#include "indoor_light_tint_applier.h"
#include "indoor_light_debug_logger.h"

#include <algorithm>

using namespace godot;

void IndoorLightController::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_chunk_manager_path", "path"), &IndoorLightController::set_chunk_manager_path);
	ClassDB::bind_method(D_METHOD("get_chunk_manager_path"), &IndoorLightController::get_chunk_manager_path);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "chunk_manager_path"), "set_chunk_manager_path", "get_chunk_manager_path");

	ClassDB::bind_method(D_METHOD("set_day_night_manager_path", "path"), &IndoorLightController::set_day_night_manager_path);
	ClassDB::bind_method(D_METHOD("get_day_night_manager_path"), &IndoorLightController::get_day_night_manager_path);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "day_night_manager_path"), "set_day_night_manager_path", "get_day_night_manager_path");

	ClassDB::bind_method(D_METHOD("set_voxel_size", "size"), &IndoorLightController::set_voxel_size);
	ClassDB::bind_method(D_METHOD("get_voxel_size"), &IndoorLightController::get_voxel_size);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "voxel_size", PROPERTY_HINT_RANGE, "0.1,16.0,0.05"), "set_voxel_size", "get_voxel_size");

	ClassDB::bind_method(D_METHOD("set_decay_per_step", "decay"), &IndoorLightController::set_decay_per_step);
	ClassDB::bind_method(D_METHOD("get_decay_per_step"), &IndoorLightController::get_decay_per_step);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "decay_per_step", PROPERTY_HINT_RANGE, "1,15,1"), "set_decay_per_step", "get_decay_per_step");

	ClassDB::bind_method(D_METHOD("set_debug_logs_enabled", "enabled"), &IndoorLightController::set_debug_logs_enabled);
	ClassDB::bind_method(D_METHOD("is_debug_logs_enabled"), &IndoorLightController::is_debug_logs_enabled);
	ClassDB::bind_method(D_METHOD("log_ceiling_light_at_world_pos", "world_pos"), &IndoorLightController::log_ceiling_light_at_world_pos);

	ClassDB::bind_method(D_METHOD("set_night_ambient_factor", "factor"), &IndoorLightController::set_night_ambient_factor);
	ClassDB::bind_method(D_METHOD("get_night_ambient_factor"), &IndoorLightController::get_night_ambient_factor);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "night_ambient_factor", PROPERTY_HINT_RANGE, "0.0,1.0,0.01"), "set_night_ambient_factor", "get_night_ambient_factor");

	ClassDB::bind_method(D_METHOD("set_bounds", "min_bound", "max_bound"), &IndoorLightController::set_bounds);
	ClassDB::bind_method(D_METHOD("rebuild_skylight"), &IndoorLightController::rebuild_skylight);
	ClassDB::bind_method(D_METHOD("get_light_level_at_block_pos", "block_pos"), &IndoorLightController::get_light_level_at_block_pos);
	ClassDB::bind_method(D_METHOD("get_light_level_at_world_pos", "world_pos"), &IndoorLightController::get_light_level_at_world_pos);
	ClassDB::bind_method(D_METHOD("get_light_at_block_pos", "block_pos"), &IndoorLightController::get_light_at_block_pos);
	ClassDB::bind_method(D_METHOD("get_light_at_world_pos", "world_pos"), &IndoorLightController::get_light_at_world_pos);
	ClassDB::bind_method(D_METHOD("apply_tint_to_node", "target", "world_pos", "base_color"), &IndoorLightController::apply_tint_to_node, DEFVAL(Color(1.0f, 1.0f, 1.0f, 1.0f)));
}

ChunkManager *IndoorLightController::_resolve_chunk_manager() const {
	return IndoorLightWorldHelper::resolve_chunk_manager(this, _chunk_manager, _chunk_manager_path);
}

bool IndoorLightController::_is_block_opaque(const Vector3i &block_pos) const {
	return IndoorLightWorldHelper::is_block_opaque(
		this,
		_chunk_manager,
		_chunk_manager_path,
		block_pos,
		_warned_missing_cm
	);
}

float IndoorLightController::_get_time_of_day_factor() const {
	return IndoorLightTintApplier::compute_time_of_day_factor(
		this,
		_day_night_manager_path,
		_night_ambient_factor
	);
}

Vector3i IndoorLightController::_world_to_block(const Vector3 &world_pos) const {
	return IndoorLightWorldHelper::world_to_block(world_pos, _voxel_size);
}

void IndoorLightController::set_debug_logs_enabled(bool enabled) {
	_enable_debug_logs = enabled;
}

bool IndoorLightController::is_debug_logs_enabled() const {
	return _enable_debug_logs;
}

void IndoorLightController::log_ceiling_light_at_world_pos(const Vector3 &world_pos) const {
	const Vector3i below_pos = _world_to_block(world_pos);
	const Vector3i ceiling_pos = below_pos + Vector3i(0, 1, 0);

	const int below_lvl = get_light_level_at_block_pos(below_pos);
	const bool below_opaque = _is_block_opaque(below_pos);
	const int ceil_lvl = get_light_level_at_block_pos(ceiling_pos);
	const bool ceil_opaque = _is_block_opaque(ceiling_pos);

	IndoorLightDebugLogger::log_ceiling_light_at_world_pos(
		_grid,
		world_pos,
		below_pos,
		below_lvl,
		below_opaque,
		ceil_lvl,
		ceil_opaque
	);
}

void IndoorLightController::debug_log_at_world_pos(const Vector3 &world_pos) const {
	const Vector3i bpos = _world_to_block(world_pos);
	const float tod_factor = _get_time_of_day_factor();
	const int level = get_light_level_at_block_pos(bpos);
	const float norm_light = get_light_at_block_pos(bpos);

	IndoorLightDebugLogger::debug_log_at_world_pos(
		_enable_debug_logs,
		_grid,
		world_pos,
		bpos,
		tod_factor,
		level,
		norm_light
	);
}

void IndoorLightController::set_chunk_manager(ChunkManager *p_chunk_manager) {
	_chunk_manager = p_chunk_manager;
	_warned_missing_cm = false;
}

ChunkManager *IndoorLightController::get_chunk_manager() const {
	return _resolve_chunk_manager();
}

void IndoorLightController::set_chunk_manager_path(const NodePath &path) {
	_chunk_manager_path = path;
	_warned_missing_cm = false;
}

NodePath IndoorLightController::get_chunk_manager_path() const {
	return _chunk_manager_path;
}

void IndoorLightController::set_day_night_manager_path(const NodePath &path) {
	_day_night_manager_path = path;
}

NodePath IndoorLightController::get_day_night_manager_path() const {
	return _day_night_manager_path;
}

void IndoorLightController::set_voxel_size(float size) {
	_voxel_size = std::max(0.05f, size);
}

float IndoorLightController::get_voxel_size() const {
	return _voxel_size;
}

void IndoorLightController::set_decay_per_step(int decay) {
	_grid.set_decay_per_step(decay);
}

int IndoorLightController::get_decay_per_step() const {
	return _grid.get_decay_per_step();
}

void IndoorLightController::set_night_ambient_factor(float factor) {
	_night_ambient_factor = std::clamp(factor, 0.0f, 1.0f);
}

float IndoorLightController::get_night_ambient_factor() const {
	return _night_ambient_factor;
}

void IndoorLightController::set_bounds(const Vector3i &min_bound, const Vector3i &max_bound) {
	_grid.set_bounds(min_bound, max_bound);
}

void IndoorLightController::rebuild_skylight() {
	ChunkManager *chunk_manager = _resolve_chunk_manager();
	if (chunk_manager == nullptr) {
		_is_block_opaque(Vector3i());
		_grid.recompute([](const Vector3i &) {
			return false;
		});
		return;
	}

	const auto opaque_blocks = IndoorLightWorldHelper::build_opaque_block_snapshot(chunk_manager);
	_grid.recompute([&opaque_blocks](const Vector3i &pos) {
		return opaque_blocks.contains(pos);
	});
}

int IndoorLightController::get_light_level_at_block_pos(const Vector3i &block_pos) const {
	const int sky_level = _grid.get_skylight_level(block_pos);
	if (sky_level <= SkylightGrid::MIN_LIGHT_LEVEL) {
		return SkylightGrid::MIN_LIGHT_LEVEL;
	}
	if (_is_block_opaque(block_pos)) {
		return SkylightGrid::MIN_LIGHT_LEVEL;
	}
	if (sky_level < SkylightGrid::MAX_LIGHT_LEVEL) {
		return sky_level;
	}
	const float tod_factor = _get_time_of_day_factor();
	const float scaled = static_cast<float>(sky_level) * tod_factor;
	return std::clamp(
		static_cast<int>(std::lround(scaled)),
		SkylightGrid::MIN_LIGHT_LEVEL,
		SkylightGrid::MAX_LIGHT_LEVEL
	);
}

int IndoorLightController::get_light_level_at_world_pos(const Vector3 &world_pos) const {
	debug_log_at_world_pos(world_pos);
	return get_light_level_at_block_pos(_world_to_block(world_pos));
}

float IndoorLightController::get_light_at_block_pos(const Vector3i &block_pos) const {
	const int level = get_light_level_at_block_pos(block_pos);
	return static_cast<float>(level) / static_cast<float>(SkylightGrid::MAX_LIGHT_LEVEL);
}

float IndoorLightController::get_light_at_world_pos(const Vector3 &world_pos) const {
	return get_light_at_block_pos(_world_to_block(world_pos));
}

void IndoorLightController::mark_dirty_range(const Vector3i &min_pos, const Vector3i &max_pos) {
	_grid.mark_dirty(min_pos, max_pos);
}

void IndoorLightController::rebuild_skylight_dirty() {
	if (!_grid.has_dirty()) {
		return;
	}

	ChunkManager *chunk_manager = _resolve_chunk_manager();
	if (chunk_manager == nullptr) {
		_is_block_opaque(Vector3i());
		_grid.recompute_dirty([](const Vector3i &) {
			return false;
		});
		return;
	}

	const auto opaque_blocks = IndoorLightWorldHelper::build_opaque_block_snapshot(chunk_manager);
	_grid.recompute_dirty([&opaque_blocks](const Vector3i &pos) {
		return opaque_blocks.contains(pos);
	});
}

void IndoorLightController::apply_tint_to_node(Node *target, const Vector3 &world_pos, const Color &base_color) const {
	if (target == nullptr) {
		return;
	}
	const float light = get_light_at_world_pos(world_pos);
	IndoorLightTintApplier::apply_tint_to_node(target, light, base_color);
}