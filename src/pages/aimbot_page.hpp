#pragma once

#include <src/ui/widgets.hpp>

class c_aimbot_page
{
public:
	auto render ( aimbot_settings_t& values, float top ) -> void;

private:
	auto draw_general ( aimbot_settings_t& values ) -> void;
	auto draw_targeting ( aimbot_settings_t& values ) -> void;
	auto draw_behavior ( aimbot_settings_t& values ) -> void;
	auto draw_accuracy ( aimbot_settings_t& values ) -> void;
};

inline auto aimbot_page = std::make_shared< c_aimbot_page > ( );
