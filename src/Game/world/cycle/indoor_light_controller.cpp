#include "indoor_light_controller.h"
#include "../chunk/chunk_manager.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/light3d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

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

bool IndoorLightController::_is_block_opaque(const Vector3i &block_pos) const {
	if (_chunk_manager == nullptr) {
		UtilityFunctions::print(vformat("[SkylightDebug][Opaque] pos=%s -> false (_chunk_manager is NULL)", block_pos));
		return false;
	}
	bool solid = _chunk_manager->is_block_solid(block_pos);
	return solid;
}

float IndoorLightController::_get_time_of_day_factor() const {
	if (_day_night_manager_path.is_empty()) {
		return 1.0f;
	}
	Node *dn = get_node_or_null(_day_night_manager_path);
	if (dn == nullptr) {
		UtilityFunctions::print(vformat("[SkylightDebug][TOD] path=%s is NULL -> factor=1.0", _day_night_manager_path));
		return 1.0f;
	}

	int phase = dn->get("phase");
	float progress = static_cast<float>(static_cast<double>(dn->call("get_phase_progress")));

	if (phase == 0) {
		float to_night = (progress > 0.8f) ? std::clamp((progress - 0.8f) / 0.2f, 0.0f, 1.0f) : 0.0f;
		return 1.0f + (_night_ambient_factor - 1.0f) * to_night;
	} else {
		float to_day = (progress > 0.8f) ? std::clamp((progress - 0.8f) / 0.2f, 0.0f, 1.0f) : 0.0f;
		return _night_ambient_factor + (1.0f - _night_ambient_factor) * to_day;
	}
}

void IndoorLightController::debug_log_at_world_pos(const Vector3 &world_pos) const {
	Vector3i bpos = _world_to_block(world_pos);
	bool has_cm = (_chunk_manager != nullptr);
	bool solid_self = _is_block_opaque(bpos);
	bool solid_above1 = _is_block_opaque(bpos + Vector3i(0, 1, 0));
	bool solid_above2 = _is_block_opaque(bpos + Vector3i(0, 2, 0));
	int sky_level = _grid.get_skylight_level(bpos);
	float tod_factor = _get_time_of_day_factor();
	int level = get_light_level_at_block_pos(bpos);
	float norm_light = get_light_at_block_pos(bpos);

	UtilityFunctions::print(vformat(
		"[SkylightDebug] world=%s block=%s voxel_size=%.2f cm=%s cm_path=%s solid(0,+1,+2)=(%s,%s,%s) sky=%d tod=%.3f level=%d norm=%.3f",
		world_pos,
		bpos,
		_voxel_size,
		has_cm ? "OK" : "NULL",
		_chunk_manager_path,
		solid_self ? "1" : "0",
		solid_above1 ? "1" : "0",
		solid_above2 ? "1" : "0",
		sky_level,
		tod_factor,
		level,
		norm_light
	));
}

Vector3i IndoorLightController::_world_to_block(const Vector3 &world_pos) const {
	float s = std::max(0.05f, _voxel_size);
	return Vector3i(
		static_cast<int>(std::floor(world_pos.x / s)),
		static_cast<int>(std::floor(world_pos.y / s)),
		static_cast<int>(std::floor(world_pos.z / s))
	);
}

void IndoorLightController::set_chunk_manager(ChunkManager *p_chunk_manager) {
	_chunk_manager = p_chunk_manager;
	UtilityFunctions::print(vformat("[SkylightDebug][SetChunkManager] ptr=%s", (_chunk_manager != nullptr) ? "OK" : "NULL"));
}

ChunkManager *IndoorLightController::get_chunk_manager() const {
	return _chunk_manager;
}

void IndoorLightController::set_chunk_manager_path(const NodePath &path) {
	_chunk_manager_path = path;
	UtilityFunctions::print(vformat("[SkylightDebug][SetChunkManagerPath] path=%s", _chunk_manager_path));
}

NodePath IndoorLightController::get_chunk_manager_path() const {
	return _chunk_manager_path;
}

void IndoorLightController::set_day_night_manager_path(const NodePath &path) {
	_day_night_manager_path = path;
	UtilityFunctions::print(vformat("[SkylightDebug][SetDayNightPath] path=%s", _day_night_manager_path));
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
	UtilityFunctions::print(vformat("[SkylightDebug][SetBounds] min=%s max=%s decay=%d", min_bound, max_bound, _grid.get_decay_per_step()));
}

void IndoorLightController::rebuild_skylight() {
	UtilityFunctions::print(vformat("[SkylightDebug][RebuildStart] cm=%s decay=%d", (_chunk_manager != nullptr) ? "OK" : "NULL", _grid.get_decay_per_step()));
	_grid.recompute([this](const Vector3i &pos) {
		return _is_block_opaque(pos);
	});
	UtilityFunctions::print("[SkylightDebug][RebuildDone]");
}

int IndoorLightController::get_light_level_at_block_pos(const Vector3i &block_pos) const {
	int sky_level = _grid.get_skylight_level(block_pos);
	float tod_factor = (sky_level == SkylightGrid::MAX_LIGHT_LEVEL) ? _get_time_of_day_factor() : 1.0f;
	float scaled = static_cast<float>(sky_level) * tod_factor;
	int level = std::clamp(static_cast<int>(std::lround(scaled)), SkylightGrid::MIN_LIGHT_LEVEL, SkylightGrid::MAX_LIGHT_LEVEL);
	UtilityFunctions::print(vformat("[SkylightDebug][BlockLevel] pos=%s sky=%d tod=%.3f scaled=%.3f -> level=%d", block_pos, sky_level, tod_factor, scaled, level));
	return level;
}

int IndoorLightController::get_light_level_at_world_pos(const Vector3 &world_pos) const {
	debug_log_at_world_pos(world_pos);
	return get_light_level_at_block_pos(_world_to_block(world_pos));
}

float IndoorLightController::get_light_at_block_pos(const Vector3i &block_pos) const {
	int level = get_light_level_at_block_pos(block_pos);
	return static_cast<float>(level) / static_cast<float>(SkylightGrid::MAX_LIGHT_LEVEL);
}

float IndoorLightController::get_light_at_world_pos(const Vector3 &world_pos) const {
	return get_light_at_block_pos(_world_to_block(world_pos));
}

void IndoorLightController::apply_tint_to_node(Node *target, const Vector3 &world_pos, const Color &base_color) const {
	if (target == nullptr) {
		UtilityFunctions::print("[SkylightDebug][ApplyTint] target is NULL");
		return;
	}
	float light = get_light_at_world_pos(world_pos);
	Color tinted(base_color.r * light, base_color.g * light, base_color.b * light, base_color.a);
	UtilityFunctions::print(vformat("[SkylightDebug][ApplyTint] target=%s world=%s light=%.3f tinted=%s", target->get_name(), world_pos, light, tinted));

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