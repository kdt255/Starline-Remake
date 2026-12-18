#pragma once

#include <src/ui/widgets.hpp>

enum class e_material
{
	standard,
	flat,
	glow,
	ghost,
	pearlescent,
	chroma,
	custom_shader
};

class c_players_page
{
public:
	auto render ( player_settings_t& values, float top ) -> void;

private:
	auto draw_esp ( player_settings_t& values ) -> void;
	auto draw_removals ( player_settings_t& values ) -> void;
	auto draw_chams ( player_settings_t& values ) -> void;
	auto draw_layer ( std::string_view label, chams_layer_t& layer ) -> void;
	auto draw_material ( chams_layer_t& layer ) -> void;
};

inline auto players_page = std::make_shared< c_players_page > ( );
