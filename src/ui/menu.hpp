#pragma once

#include <src/pages/aimbot_page.hpp>
#include <src/pages/players_page.hpp>

enum class e_page
{
	aimbot,
	players,
	visuals,
	changer,
	misc,
	scripts
};

class c_menu
{
private:
	e_page page{ };
	std::size_t weapon{ };
	std::array< std::size_t, 6 > sections{ };
	float content_opacity{ 1.0f };
	bool drag_requested{ };

public:
	auto render ( float scale ) -> void;
	auto take_drag_request ( ) -> bool;
	auto select_page ( e_page value ) -> void;

private:
	auto draw_background ( ) -> void;
	auto draw_header ( ) -> void;
	auto draw_navigation ( ) -> void;
	auto draw_tools ( ) -> void;
	auto draw_weapon_bar ( ) -> void;
	auto draw_weapon_actions ( ) -> void;
	auto draw_content ( ) -> void;
	auto draw_footer ( ) -> void;
	auto draw_accent_line ( float y ) -> void;
	auto draw_tool ( std::string_view name, e_icon icon, float x, float y, float width ) -> void;
	auto get_sections ( ) -> std::span< const std::string_view >;
	auto restart_transition ( ) -> void;
};

inline auto menu = std::make_shared< c_menu > ( );
