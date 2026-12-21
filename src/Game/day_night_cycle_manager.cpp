#include "day_night_cycle_manager.h"

using namespace godot;

DayNightCycleManager::DayNightCycleManager() {
	set_process(true);
}

void DayNightCycleManager::_bind_methods() {
	BIND_ENUM_CONSTANT(PHASE_DAY);
	BIND_ENUM_CONSTANT(PHASE_NIGHT);

	ADD_SIGNAL(MethodInfo("day_changed", PropertyInfo(Variant::INT, "day")));
	ADD_SIGNAL(MethodInfo("phase_changed", PropertyInfo(Variant::INT, "phase")));

	ClassDB::bind_method(D_METHOD("set_day", "day"), &DayNightCycleManager::set_day);
	ClassDB::bind_method(D_METHOD("get_day"), &DayNightCycleManager::get_day);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "day", PROPERTY_HINT_RANGE, "1,9999,1"), "set_day", "get_day");

	ClassDB::bind_method(D_METHOD("set_phase", "phase"), &DayNightCycleManager::set_phase);
	ClassDB::bind_method(D_METHOD("get_phase"), &DayNightCycleManager::get_phase);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "phase", PROPERTY_HINT_ENUM, "Day,Night"), "set_phase", "get_phase");

	ClassDB::bind_method(D_METHOD("set_elapsed", "elapsed"), &DayNightCycleManager::set_elapsed);
	ClassDB::bind_method(D_METHOD("get_elapsed"), &DayNightCycleManager::get_elapsed);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "elapsed"), "set_elapsed", "get_elapsed");

	ClassDB::bind_method(D_METHOD("set_paused", "paused"), &DayNightCycleManager::set_paused);
	ClassDB::bind_method(D_METHOD("is_paused"), &DayNightCycleManager::is_paused);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "paused"), "set_paused", "is_paused");

	ClassDB::bind_method(D_METHOD("set_first_day_duration", "seconds"), &DayNightCycleManager::set_first_day_duration);
	ClassDB::bind_method(D_METHOD("get_first_day_duration"), &DayNightCycleManager::get_first_day_duration);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "first_day_duration", PROPERTY_HINT_RANGE, "1.0,7200.0,0.1"), "set_first_day_duration", "get_first_day_duration");

	ClassDB::bind_method(D_METHOD("set_night_duration", "seconds"), &DayNightCycleManager::set_night_duration);
	ClassDB::bind_method(D_METHOD("get_night_duration"), &DayNightCycleManager::get_night_duration);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "night_duration", PROPERTY_HINT_RANGE, "1.0,7200.0,0.1"), "set_night_duration", "get_night_duration");

	ClassDB::bind_method(D_METHOD("set_day_duration", "seconds"), &DayNightCycleManager::set_day_duration);
	ClassDB::bind_method(D_METHOD("get_day_duration"), &DayNightCycleManager::get_day_duration);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "day_duration", PROPERTY_HINT_RANGE, "1.0,7200.0,0.1"), "set_day_duration", "get_day_duration");

	ClassDB::bind_method(D_METHOD("set_world_environment_path", "path"), &DayNightCycleManager::set_world_environment_path);
	ClassDB::bind_method(D_METHOD("get_world_environment_path"), &DayNightCycleManager::get_world_environment_path);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "world_environment_path", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "WorldEnvironment"), "set_world_environment_path", "get_world_environment_path");

	ClassDB::bind_method(D_METHOD("set_directional_light_path", "path"), &DayNightCycleManager::set_directional_light_path);
	ClassDB::bind_method(D_METHOD("get_directional_light_path"), &DayNightCycleManager::get_directional_light_path);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "directional_light_path", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "DirectionalLight3D"), "set_directional_light_path", "get_directional_light_path");

	ClassDB::bind_method(D_METHOD("get_phase_duration"), &DayNightCycleManager::get_phase_duration);
	ClassDB::bind_method(D_METHOD("get_phase_progress"), &DayNightCycleManager::get_phase_progress);
	ClassDB::bind_method(D_METHOD("get_remaining_time"), &DayNightCycleManager::get_remaining_time);
	ClassDB::bind_method(D_METHOD("reset_cycle", "start_day", "start_phase", "elapsed"), &DayNightCycleManager::reset_cycle, DEFVAL(1), DEFVAL(PHASE_DAY), DEFVAL(0.0));
}

void DayNightCycleManager::_notification(int p_what) {
	if (p_what == NOTIFICATION_READY) {
		_sync_visuals();
	}
}

void DayNightCycleManager::_emit_step_events(const DayNightCycleState::StepResult &step) {
	if (step.day_changed) {
		emit_signal("day_changed", _state.get_day());
	}
	if (step.phase_changed) {
		emit_signal("phase_changed", _state.get_phase());
	}
}

void DayNightCycleManager::_sync_visuals() {
	_visuals.apply(this, _state);
}

void DayNightCycleManager::_process(double delta) {
	if (!is_inside_tree()) {
		return;
	}

	DayNightCycleState::StepResult step = _state.update(delta);
	_emit_step_events(step);
	_sync_visuals();
}

void DayNightCycleManager::set_day(int p_day) {
	_state.set_day(p_day);
	_sync_visuals();
}

int DayNightCycleManager::get_day() const {
	return _state.get_day();
}

void DayNightCycleManager::set_phase(int p_phase) {
	if (_state.set_phase(p_phase)) {
		emit_signal("phase_changed", _state.get_phase());
	}
	_sync_visuals();
}

int DayNightCycleManager::get_phase() const {
	return _state.get_phase();
}

void DayNightCycleManager::set_elapsed(double p_elapsed) {
	_state.set_elapsed(p_elapsed);
	_sync_visuals();
}

double DayNightCycleManager::get_elapsed() const {
	return _state.get_elapsed();
}

double DayNightCycleManager::get_phase_duration() const {
	return _state.get_phase_duration();
}

double DayNightCycleManager::get_phase_progress() const {
	return _state.get_phase_progress();
}

double DayNightCycleManager::get_remaining_time() const {
	return _state.get_remaining_time();
}

void DayNightCycleManager::set_paused(bool p_paused) {
	_state.set_paused(p_paused);
}

bool DayNightCycleManager::is_paused() const {
	return _state.is_paused();
}

void DayNightCycleManager::set_first_day_duration(double p_seconds) {
	_state.set_first_day_duration(p_seconds);
}

double DayNightCycleManager::get_first_day_duration() const {
	return _state.get_first_day_duration();
}

void DayNightCycleManager::set_night_duration(double p_seconds) {
	_state.set_night_duration(p_seconds);
}

double DayNightCycleManager::get_night_duration() const {
	return _state.get_night_duration();
}

void DayNightCycleManager::set_day_duration(double p_seconds) {
	_state.set_day_duration(p_seconds);
}

double DayNightCycleManager::get_day_duration() const {
	return _state.get_day_duration();
}

void DayNightCycleManager::set_world_environment_path(const NodePath &p_path) {
	_visuals.set_world_environment_path(p_path);
	_sync_visuals();
}

NodePath DayNightCycleManager::get_world_environment_path() const {
	return _visuals.get_world_environment_path();
}

void DayNightCycleManager::set_directional_light_path(const NodePath &p_path) {
	_visuals.set_directional_light_path(p_path);
	_sync_visuals();
}

NodePath DayNightCycleManager::get_directional_light_path() const {
	return _visuals.get_directional_light_path();
}

void DayNightCycleManager::reset_cycle(int p_start_day, int p_start_phase, double p_elapsed) {
	DayNightCycleState::StepResult step = _state.reset(p_start_day, p_start_phase, p_elapsed);
	_sync_visuals();
	_emit_step_events(step);
}