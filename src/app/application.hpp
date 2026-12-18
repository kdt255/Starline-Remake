#pragma once

#include <src/app/renderer.hpp>
#include <src/app/window.hpp>
#include <src/ui/menu.hpp>

class c_application
{
public:
	auto setup ( HINSTANCE instance ) -> bool;
	auto run ( ) -> bool;
	auto shutdown ( ) -> void;

private:
	auto setup_interface ( ) -> bool;
	auto draw_frame ( ) -> bool;
	auto get_font_directory ( ) -> std::filesystem::path;
};

inline auto application = std::make_shared< c_application > ( );
