#pragma once

#include <src/ui/interaction.hpp>
#include <src/settings/settings.hpp>

struct selection_t
{
	std::span< const std::string_view > options{ };
	std::int32_t* single{ };
	std::span< bool > multiple{ };

public:
	auto is_selected ( std::size_t index ) const -> bool;
	auto select ( std::size_t index ) const -> void;
	auto describe ( ) const -> std::string;
};

struct dropdown_anchor_t
{
	rect_t row{ };
	float left{ };
	float right{ };
};

class c_dropdown
{
private:
	ImGuiID owner{ };
	bool opened{ };
	bool tracked{ };
	float progress{ };
	selection_t selection{ };
	dropdown_anchor_t anchor{ };

public:
	auto toggle ( ImGuiID id, const selection_t& value, const dropdown_anchor_t& position ) -> void;
	auto track ( ImGuiID id, const dropdown_anchor_t& position ) -> void;
	auto is_open ( ImGuiID id ) -> bool;
	auto close ( ) -> void;
	auto render ( ) -> void;

private:
	auto get_area ( ) -> rect_t;
	auto draw_frame ( const rect_t& area, bool above ) -> void;
	auto draw_options ( const rect_t& area ) -> void;
};

class c_color_picker
{
private:
	ImGuiID owner{ };
	bool opened{ };
	bool tracked{ };
	bool hexadecimal{ };
	bool editing{ };
	float progress{ };
	float hue{ };
	float saturation{ };
	float brightness{ };
	color_setting_t* color{ };
	rect_t anchor{ };
	std::array< char, 32 > buffer{ };
	std::vector< ImVec4 > presets{ };

public:
	auto toggle ( ImGuiID id, color_setting_t& value, const rect_t& position ) -> void;
	auto track ( ImGuiID id, const rect_t& position ) -> void;
	auto is_open ( ImGuiID id ) -> bool;
	auto close ( ) -> void;
	auto render ( ) -> void;

private:
	auto get_area ( ) -> rect_t;
	auto load_components ( ) -> void;
	auto store_components ( ) -> void;
	auto draw_field ( const rect_t& area ) -> void;
	auto draw_hue ( const rect_t& area ) -> void;
	auto draw_alpha ( const rect_t& area ) -> void;
	auto draw_handle ( float x, const rect_t& area ) -> void;
	auto draw_modes ( const rect_t& area ) -> void;
	auto draw_presets ( const rect_t& area ) -> void;
	auto draw_value ( const rect_t& area ) -> void;
	auto format_value ( ) -> std::string;
	auto parse_value ( ) -> void;
};

class c_popups
{
public:
	c_dropdown dropdown{ };
	c_color_picker color_picker{ };

public:
	auto close ( ) -> void;
	auto render ( ) -> void;
	auto begin_window ( const char* name, const rect_t& area ) -> ImDrawList*;
	auto end_window ( ImDrawList* previous ) -> void;
};

inline auto popups = std::make_shared< c_popups > ( );
