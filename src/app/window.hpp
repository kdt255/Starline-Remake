#pragma once

#include <external/includes.hpp>

class c_window
{
private:
	HWND handle{ };
	float scale{ 1.0f };
	bool resized{ };
	bool closed{ };

public:
	auto setup ( HINSTANCE instance, float design_width, float design_height ) -> bool;
	auto poll ( ) -> bool;
	auto show ( ) -> void;
	auto begin_drag ( ) -> void;
	auto shutdown ( ) -> void;
	auto take_resize ( ) -> bool;
	auto is_minimized ( ) -> bool;
	auto get_handle ( ) -> HWND;
	auto get_scale ( ) -> float;
	auto get_size ( ) -> SIZE;

private:
	float design_width{ };
	float design_height{ };

private:
	auto handle_message ( UINT message, WPARAM first, LPARAM second ) -> LRESULT;
	static auto CALLBACK procedure ( HWND window, UINT message, WPARAM first, LPARAM second ) -> LRESULT;
};

inline auto window = std::make_shared< c_window > ( );
