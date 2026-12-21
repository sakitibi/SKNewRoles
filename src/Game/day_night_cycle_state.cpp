#include "day_night_cycle_state.h"

#include <algorithm>

using namespace godot;

void DayNightCycleState::_advance_phase(StepResult &out_result) {
	if (_phase == PHASE_DAY) {
		_phase = PHASE_NIGHT;
		_elapsed = 0.0;
		out_result.phase_changed = true;
	} else {
		_phase = PHASE_DAY;
		_elapsed = 0.0;
		_day += 1;
		out_result.day_changed = true;
		out_result.phase_changed = true;
	}
}

DayNightCycleState::StepResult DayNightCycleState::update(double delta) {
	StepResult result;
	if (_paused) {
		return result;
	}

	_elapsed += std::max(0.0, delta);

	while (_elapsed >= get_phase_duration()) {
		_elapsed -= get_phase_duration();
		_advance_phase(result);
	}

	return result;
}

DayNightCycleState::StepResult DayNightCycleState::reset(int start_day, int start_phase, double elapsed) {
	int prev_day = _day;
	int prev_phase = _phase;

	_day = std::max(1, start_day);
	_phase = (start_phase == PHASE_NIGHT) ? PHASE_NIGHT : PHASE_DAY;
	_elapsed = std::max(0.0, elapsed);

	return StepResult{
		_day != prev_day,
		_phase != prev_phase
	};
}

void DayNightCycleState::set_day(int day) {
	_day = std::max(1, day);
}

int DayNightCycleState::get_day() const {
	return _day;
}

bool DayNightCycleState::set_phase(int phase) {
	int next_phase = (phase == PHASE_NIGHT) ? PHASE_NIGHT : PHASE_DAY;
	if (_phase == next_phase) {
		return false;
	}
	_phase = next_phase;
	_elapsed = 0.0;
	return true;
}

int DayNightCycleState::get_phase() const {
	return _phase;
}

void DayNightCycleState::set_elapsed(double elapsed) {
	_elapsed = std::max(0.0, elapsed);
}

double DayNightCycleState::get_elapsed() const {
	return _elapsed;
}

void DayNightCycleState::set_paused(bool paused) {
	_paused = paused;
}

bool DayNightCycleState::is_paused() const {
	return _paused;
}

void DayNightCycleState::set_first_day_duration(double seconds) {
	_first_day_duration = std::max(0.1, seconds);
}

double DayNightCycleState::get_first_day_duration() const {
	return _first_day_duration;
}

void DayNightCycleState::set_night_duration(double seconds) {
	_night_duration = std::max(0.1, seconds);
}

double DayNightCycleState::get_night_duration() const {
	return _night_duration;
}

void DayNightCycleState::set_day_duration(double seconds) {
	_day_duration = std::max(0.1, seconds);
}

double DayNightCycleState::get_day_duration() const {
	return _day_duration;
}

double DayNightCycleState::get_phase_duration() const {
	if (_phase == PHASE_NIGHT) {
		return std::max(0.1, _night_duration);
	}
	return (_day <= 1) ? std::max(0.1, _first_day_duration) : std::max(0.1, _day_duration);
}

double DayNightCycleState::get_phase_progress() const {
	double dur = get_phase_duration();
	if (dur <= 0.0) {
		return 0.0;
	}
	return std::clamp(_elapsed / dur, 0.0, 1.0);
}

double DayNightCycleState::get_remaining_time() const {
	return std::max(0.0, get_phase_duration() - _elapsed);
}