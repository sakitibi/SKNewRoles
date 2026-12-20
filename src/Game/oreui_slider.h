#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/range.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>

namespace godot {
	class OreUISlider : public Range {
		GDCLASS(OreUISlider, Range);

		private:
			bool _dragging = false;
			bool _hovered = false;
			bool _signals_connected = false;

			Color _groove_color = Color(0.08f, 0.09f, 0.11f, 1.0f);
			Color _groove_border_color = Color(0.24f, 0.28f, 0.34f, 1.0f);
			Color _fill_color = Color(0.20f, 0.58f, 0.37f, 1.0f);
			Color _grabber_color = Color(0.84f, 0.88f, 0.92f, 1.0f);
			Color _grabber_hover_color = Color(0.55f, 0.92f, 0.68f, 1.0f);
			Color _grabber_border_color = Color(0.11f, 0.13f, 0.16f, 1.0f);

			float _track_height = 20.0f;
			float _grabber_width = 18.0f;
			float _grabber_height = 36.0f;
			float _border_width = 2.0f;

			Rect2 _track_rect;
			Rect2 _grabber_rect;

			void _update_geometry();
			void _set_value_from_x(float local_x);
			void _draw_sharp_rect(const Rect2 &rect, const Color &fill, const Color &border, float border_px);
			void _on_range_changed(double p_new_value = 0.0);

		protected:
			static void _bind_methods();
			void _notification(int what);

		public:
			OreUISlider();
			~OreUISlider() override = default;

			void _gui_input(const Ref<InputEvent> &event) override;

			void set_track_height(float p_height);
			float get_track_height() const;

			void set_grabber_width(float p_width);
			float get_grabber_width() const;

			void set_grabber_height(float p_height);
			float get_grabber_height() const;

			void set_border_width(float p_width);
			float get_border_width() const;

			void set_groove_color(const Color &p_color);
			Color get_groove_color() const;

			void set_fill_color(const Color &p_color);
			Color get_fill_color() const;

			void set_grabber_color(const Color &p_color);
			Color get_grabber_color() const;

			void set_grabber_hover_color(const Color &p_color);
			Color get_grabber_hover_color() const;
		};
}