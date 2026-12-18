#pragma once

#include <src/ui/theme.hpp>
#include <src/ui/fonts.hpp>
#include <src/ui/avatar.hpp>

struct text_metrics_t
{
	ImFont* font{ };
	ImFontBaked* baked{ };
	float size{ };
	float ratio{ };
	float advance{ };
	float pitch{ };
};

struct rect_t
{
	float x{ };
	float y{ };
	float width{ };
	float height{ };

public:
	auto right ( ) const -> float
	{
		return this->x + this->width;
	}

	auto bottom ( ) const -> float
	{
		return this->y + this->height;
	}

	auto center_x ( ) const -> float
	{
		return this->x + this->width * 0.5f;
	}

	auto center_y ( ) const -> float
	{
		return this->y + this->height * 0.5f;
	}

	auto contains ( ImVec2 point ) const -> bool
	{
		return point.x >= this->x && point.y >= this->y && point.x < this->right ( ) && point.y < this->bottom ( );
	}

	auto expanded ( float amount ) const -> rect_t
	{
		return rect_t{ this->x - amount, this->y - amount, this->width + amount * 2.0f, this->height + amount * 2.0f };
	}
};

enum class e_icon
{
	aimbot,
	players,
	visuals,
	changer,
	misc,
	scripts,
	search,
	save,
	layers,
	branch,
	plus,
	reset
};

enum class e_direction
{
	down,
	up,
	right
};

class c_canvas
{
private:
	ImDrawList* draw_list{ };
	ImVec2 origin{ };
	float scale{ 1.0f };
	float opacity{ 1.0f };

public:
	auto begin_frame ( ImVec2 frame_origin, float frame_scale ) -> void;
	auto attach ( ImDrawList* target ) -> ImDrawList*;
	auto set_opacity ( float value ) -> void;

public:
	auto to_device ( float x, float y ) -> ImVec2;
	auto to_device ( const rect_t& area ) -> ImRect;
	auto to_design ( ImVec2 position ) -> ImVec2;
	auto get_scale ( ) -> float;
	auto get_stroke ( ) -> float;
	auto get_mouse ( ) -> ImVec2;

public:
	auto push_clip ( const rect_t& area ) -> void;
	auto pop_clip ( ) -> void;
	auto split_layers ( ) -> void;
	auto select_layer ( std::int32_t layer ) -> void;
	auto merge_layers ( ) -> void;

public:
	auto fill ( const rect_t& area, ImU32 color, float rounding = 0.0f, std::int32_t corners = pp::Corner_All ) -> void;
	auto stroke ( const rect_t& area, ImU32 color, float rounding = 0.0f, std::int32_t corners = pp::Corner_All ) -> void;
	auto gradient ( const rect_t& area, float angle, std::span< const pp::GradientStop > stops, float rounding = 0.0f, std::int32_t corners = pp::Corner_All ) -> void;
	auto shadow ( const rect_t& area, float rounding, float blur, float offset, ImU32 color ) -> void;
	auto checkerboard ( const rect_t& area, float cell, ImU32 first, ImU32 second ) -> void;
	auto circle ( float x, float y, float radius, ImU32 color ) -> void;
	auto ring ( float x, float y, float radius, float thickness, ImU32 color ) -> void;
	auto horizontal_line ( float left, float right, float y, ImU32 color ) -> void;
	auto vertical_line ( float x, float top, float bottom, ImU32 color ) -> void;
	auto polyline ( std::span< const ImVec2 > points, ImU32 color, float thickness ) -> void;

public:
	auto text ( const text_style_t& style, float x, float baseline, std::string_view value, ImU32 color ) -> void;
	auto text_right ( const text_style_t& style, float right, float baseline, std::string_view value, ImU32 color ) -> void;
	auto text_centered ( const text_style_t& style, float center, float baseline, std::string_view value, ImU32 color ) -> void;
	auto get_text_width ( const text_style_t& style, std::string_view value ) -> float;

public:
	auto icon ( e_icon value, float x, float y, float width, ImU32 color ) -> void;
	auto chevron ( e_direction direction, float x, float y, float size, float thickness, ImU32 color ) -> void;
	auto check_mark ( float x, float y, ImU32 color ) -> void;
	auto palette ( float x, float y, ImU32 color, ImU32 background, ImU32 primary, ImU32 secondary ) -> void;
	auto profile_picture ( float x, float y, float radius ) -> void;

public:
	static auto mix ( ImU32 from, ImU32 to, float amount ) -> ImU32;
	static auto fade ( ImU32 color, float amount ) -> ImU32;

private:
	auto get_text_metrics ( const text_style_t& style ) -> text_metrics_t;
	auto apply_opacity ( ImU32 color ) -> ImU32;
	auto font_icon ( ImWchar glyph, float x, float y, float width, ImU32 color ) -> void;
	auto aimbot_icon ( float x, float y, float width, ImU32 color ) -> void;
	auto changer_icon ( float x, float y, float width, ImU32 color ) -> void;
	auto layers_icon ( float x, float y, float width, ImU32 color ) -> void;
};

inline auto canvas = std::make_shared< c_canvas > ( );
