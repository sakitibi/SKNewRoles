#include "oreui_slider.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>

using namespace godot;

OreUISlider::OreUISlider() {
	set_custom_minimum_size(Vector2(120.0f, 44.0f));
	set_step(1.0);
	set_min(0.0);
	set_max(5.0);
	set_value(1.0);
	set_focus_mode(FOCUS_CLICK);
	set_mouse_filter(MOUSE_FILTER_STOP);
}

void OreUISlider::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_on_range_changed", "value"), &OreUISlider::_on_range_changed, DEFVAL(0.0));

	ClassDB::bind_method(D_METHOD("set_track_height", "height"), &OreUISlider::set_track_height);
	ClassDB::bind_method(D_METHOD("get_track_height"), &OreUISlider::get_track_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "track_height"), "set_track_height", "get_track_height");

	ClassDB::bind_method(D_METHOD("set_grabber_width", "width"), &OreUISlider::set_grabber_width);
	ClassDB::bind_method(D_METHOD("get_grabber_width"), &OreUISlider::get_grabber_width);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "grabber_width"), "set_grabber_width", "get_grabber_width");

	ClassDB::bind_method(D_METHOD("set_grabber_height", "height"), &OreUISlider::set_grabber_height);
	ClassDB::bind_method(D_METHOD("get_grabber_height"), &OreUISlider::get_grabber_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "grabber_height"), "set_grabber_height", "get_grabber_height");

	ClassDB::bind_method(D_METHOD("set_border_width", "width"), &OreUISlider::set_border_width);
	ClassDB::bind_method(D_METHOD("get_border_width"), &OreUISlider::get_border_width);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "border_width"), "set_border_width", "get_border_width");

	ClassDB::bind_method(D_METHOD("set_groove_color", "color"), &OreUISlider::set_groove_color);
	ClassDB::bind_method(D_METHOD("get_groove_color"), &OreUISlider::get_groove_color);
	ADD_PROPERTY(PropertyInfo(Variant::COLOR, "groove_color"), "set_groove_color", "get_groove_color");

	ClassDB::bind_method(D_METHOD("set_fill_color", "color"), &OreUISlider::set_fill_color);
	ClassDB::bind_method(D_METHOD("get_fill_color"), &OreUISlider::get_fill_color);
	ADD_PROPERTY(PropertyInfo(Variant::COLOR, "fill_color"), "set_fill_color", "get_fill_color");

	ClassDB::bind_method(D_METHOD("set_grabber_color", "color"), &OreUISlider::set_grabber_color);
	ClassDB::bind_method(D_METHOD("get_grabber_color"), &OreUISlider::get_grabber_color);
	ADD_PROPERTY(PropertyInfo(Variant::COLOR, "grabber_color"), "set_grabber_color", "get_grabber_color");

	ClassDB::bind_method(D_METHOD("set_grabber_hover_color", "color"), &OreUISlider::set_grabber_hover_color);
	ClassDB::bind_method(D_METHOD("get_grabber_hover_color"), &OreUISlider::get_grabber_hover_color);
	ADD_PROPERTY(PropertyInfo(Variant::COLOR, "grabber_hover_color"), "set_grabber_hover_color", "get_grabber_hover_color");
}

void OreUISlider::_on_range_changed(double) {
	_update_geometry();
	queue_redraw();
}

void OreUISlider::_notification(int what) {
	switch (what) {
		case NOTIFICATION_MOUSE_ENTER:
			_hovered = true;
			queue_redraw();
			break;
		case NOTIFICATION_MOUSE_EXIT:
			_hovered = false;
			queue_redraw();
			break;
		case NOTIFICATION_ENTER_TREE:
			if (!_signals_connected) {
				connect("value_changed", Callable(this, "_on_range_changed"));
				connect("changed", Callable(this, "_on_range_changed").bind(0.0));
				_signals_connected = true;
			}
			_update_geometry();
			queue_redraw();
			break;
		case NOTIFICATION_RESIZED:
		case NOTIFICATION_THEME_CHANGED:
			_update_geometry();
			queue_redraw();
			break;
		case NOTIFICATION_DRAW: {
			_update_geometry();

			// 溝（背景＋枠線）
			_draw_sharp_rect(_track_rect, _groove_color, _groove_border_color, _border_width);

			// 進行バー
			double min_v = get_min();
			double max_v = get_max();
			double cur_v = get_value();
			double ratio = (max_v > min_v) ? std::clamp((cur_v - min_v) / (max_v - min_v), 0.0, 1.0) : 0.0;

			float inner_left = _track_rect.position.x + _border_width;
			float inner_top = _track_rect.position.y + _border_width;
			float inner_width = std::max(0.0f, _track_rect.size.x - _border_width * 2.0f);
			float inner_height = std::max(0.0f, _track_rect.size.y - _border_width * 2.0f);
			float fill_w = static_cast<float>(inner_width * ratio);

			if (fill_w > 0.5f) {
				Rect2 fill_rect(inner_left, inner_top, fill_w, inner_height);
				draw_rect(fill_rect, _fill_color, true);
			}

			// 角張ったつまみ
			bool hovered = _hovered || _dragging;
			Color active_grabber = hovered ? _grabber_hover_color : _grabber_color;
			_draw_sharp_rect(_grabber_rect, active_grabber, _grabber_border_color, _border_width);
			break;
		}
		default:
			break;
	}
}

void OreUISlider::_update_geometry() {
	Vector2 sz = get_size();
	float pad_x = _grabber_width * 0.5f;
	float track_w = std::max(8.0f, sz.x - pad_x * 2.0f);
	float track_y = (sz.y - _track_height) * 0.5f;

	_track_rect = Rect2(pad_x, track_y, track_w, _track_height);

	double min_v = get_min();
	double max_v = get_max();
	double cur_v = get_value();
	double ratio = (max_v > min_v) ? std::clamp((cur_v - min_v) / (max_v - min_v), 0.0, 1.0) : 0.0;

	float center_x = _track_rect.position.x + static_cast<float>(_track_rect.size.x * ratio);
	float grabber_x = center_x - _grabber_width * 0.5f;
	float grabber_y = (sz.y - _grabber_height) * 0.5f;

	_grabber_rect = Rect2(grabber_x, grabber_y, _grabber_width, _grabber_height);
}

void OreUISlider::_set_value_from_x(float local_x) {
	double min_v = get_min();
	double max_v = get_max();
	if (max_v <= min_v || _track_rect.size.x <= 0.0f) {
		return;
	}

	double ratio = std::clamp((static_cast<double>(local_x) - _track_rect.position.x) / _track_rect.size.x, 0.0, 1.0);
	double raw = min_v + ratio * (max_v - min_v);
	double st = get_step();
	if (st > 0.0) {
		raw = min_v + std::round((raw - min_v) / st) * st;
	}
	raw = std::clamp(raw, min_v, max_v);

	set_value(raw);
	queue_redraw();
}

void OreUISlider::_gui_input(const Ref<InputEvent> &event) {
	Ref<InputEventMouseButton> mb = event;
	if (mb.is_valid() && mb->get_button_index() == MOUSE_BUTTON_LEFT) {
		if (mb->is_pressed()) {
			_dragging = true;
			_set_value_from_x(mb->get_position().x);
			accept_event();
		} else {
			_dragging = false;
			_set_value_from_x(mb->get_position().x);
			accept_event();
		}
		return;
	}

	Ref<InputEventMouseMotion> mm = event;
	if (mm.is_valid() && _dragging) {
		_set_value_from_x(mm->get_position().x);
		accept_event();
	}
}

void OreUISlider::_draw_sharp_rect(const Rect2 &rect, const Color &fill, const Color &border, float border_px) {
	draw_rect(rect, fill, true);

	if (border_px > 0.0f && rect.size.x > border_px * 2.0f && rect.size.y > border_px * 2.0f) {
		draw_rect(Rect2(rect.position.x, rect.position.y, rect.size.x, border_px), border, true);
		draw_rect(Rect2(rect.position.x, rect.position.y + rect.size.y - border_px, rect.size.x, border_px), border, true);
		draw_rect(Rect2(rect.position.x, rect.position.y, border_px, rect.size.y), border, true);
		draw_rect(Rect2(rect.position.x + rect.size.x - border_px, rect.position.y, border_px, rect.size.y), border, true);
	}
}

void OreUISlider::set_track_height(float p_height) {
	_track_height = std::max(2.0f, p_height);
	_update_geometry();
	queue_redraw();
}

float OreUISlider::get_track_height() const {
	return _track_height;
}

void OreUISlider::set_grabber_width(float p_width) {
	_grabber_width = std::max(4.0f, p_width);
	_update_geometry();
	queue_redraw();
}

float OreUISlider::get_grabber_width() const {
	return _grabber_width;
}

void OreUISlider::set_grabber_height(float p_height) {
	_grabber_height = std::max(4.0f, p_height);
	_update_geometry();
	queue_redraw();
}

float OreUISlider::get_grabber_height() const {
	return _grabber_height;
}

void OreUISlider::set_border_width(float p_width) {
	_border_width = std::max(0.0f, p_width);
	_update_geometry();
	queue_redraw();
}

float OreUISlider::get_border_width() const {
	return _border_width;
}

void OreUISlider::set_groove_color(const Color &p_color) {
	_groove_color = p_color;
	queue_redraw();
}

Color OreUISlider::get_groove_color() const {
	return _groove_color;
}

void OreUISlider::set_fill_color(const Color &p_color) {
	_fill_color = p_color;
	queue_redraw();
}

Color OreUISlider::get_fill_color() const {
	return _fill_color;
}

void OreUISlider::set_grabber_color(const Color &p_color) {
	_grabber_color = p_color;
	queue_redraw();
}

Color OreUISlider::get_grabber_color() const {
	return _grabber_color;
}

void OreUISlider::set_grabber_hover_color(const Color &p_color) {
	_grabber_hover_color = p_color;
	queue_redraw();
}

Color OreUISlider::get_grabber_hover_color() const {
	return _grabber_hover_color;
}