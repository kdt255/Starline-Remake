#include "players_page.hpp"

namespace player_options
{
	constexpr auto flags = std::array< std::string_view, 6 >{ "armored", "scoped", "flashed", "flash amount", "bomb", "zoom" };
	constexpr auto materials = std::array< std::string_view, 7 >{ "default", "flat", "glow", "ghost", "pearlescent", "chroma", "custom shader" };
	constexpr auto finishes = std::array< std::string_view, 3 >{ "satin", "matte", "gloss" };
	constexpr auto patterns = std::array< std::string_view, 3 >{ "none", "lines", "grid" };
}

auto c_players_page::render ( player_settings_t& values, float top ) -> void
{
	const auto height = layout::footer_top - 1.0f - top;

	widgets->begin_column ( "players_left", rect_t{ layout::column_left, top, layout::column_width, height } );
	this->draw_esp ( values );
	widgets->end_column ( );

	widgets->begin_column ( "players_right", rect_t{ layout::column_right, top, layout::column_width, height } );
	this->draw_removals ( values );
	this->draw_chams ( values );
	widgets->end_column ( );
}

auto c_players_page::draw_esp ( player_settings_t& values ) -> void
{
	widgets->begin_group ( "esp" );

	widgets->toggle ( "enabled", values.enabled );
	widgets->toggle ( "only visible", values.only_visible );
	widgets->toggle ( "only audible", values.only_audible );
	widgets->toggle ( "disable animations", values.disable_animations );
	widgets->toggle ( "bounding box", values.bounding_box, { .colors = { &values.bounding_box_color, 1 } } );
	widgets->toggle ( "name", values.name, { .colors = { &values.name_color, 1 } } );
	widgets->toggle ( "avatar", values.avatar );
	widgets->toggle ( "weapon name", values.weapon_name, { .colors = { &values.weapon_name_color, 1 } } );
	widgets->toggle ( "weapon icon", values.weapon_icon, { .colors = { &values.weapon_icon_color, 1 } } );
	widgets->toggle ( "skeleton", values.skeleton, { .colors = { &values.skeleton_color, 1 } } );
	widgets->toggle ( "visualize aimbot", values.visualize_aimbot, { .colors = values.visualize_aimbot_colors } );
	widgets->toggle ( "health bar", values.health_bar, { .colors = { &values.health_bar_color, 1 } } );
	widgets->toggle ( "ammo bar", values.ammo_bar, { .colors = { &values.ammo_bar_color, 1 } } );
	widgets->multi_combo ( "flags", values.flags, player_options::flags );
	widgets->toggle ( "sounds", values.sounds.enabled, { .expanded = &values.sounds.expanded, .colors = { &values.sounds_color, 1 } } );

	if ( widgets->begin_children ( "sounds_children", values.sounds.expanded ) )
	{
		widgets->slider ( "duration", values.sounds_duration, 0.0f, 100.0f, "%.0f" );
		widgets->end_children ( );
	}

	widgets->toggle ( "offscreen arrows", values.offscreen_arrows.enabled, { .expanded = &values.offscreen_arrows.expanded, .colors = { &values.offscreen_arrows_color, 1 } } );

	if ( widgets->begin_children ( "offscreen_arrows_children", values.offscreen_arrows.expanded ) )
	{
		widgets->slider ( "size", values.offscreen_arrows_size, 0.0f, 100.0f, "%.0f" );
		widgets->end_children ( );
	}

	widgets->end_group ( );
}

auto c_players_page::draw_removals ( player_settings_t& values ) -> void
{
	widgets->begin_group ( "removals" );

	widgets->toggle ( "ragdolls", values.remove_ragdolls );

	widgets->end_group ( );
}

auto c_players_page::draw_chams ( player_settings_t& values ) -> void
{
	widgets->begin_group ( "chams" );

	this->draw_layer ( "visible", values.visible );
	this->draw_layer ( "invisible", values.invisible );
	this->draw_layer ( "overlay", values.overlay );
	this->draw_layer ( "ragdoll", values.ragdoll );
	this->draw_layer ( "backtrack", values.backtrack );
	this->draw_layer ( "on hit", values.on_hit );

	widgets->toggle ( "glow", values.glow, { .colors = { &values.glow_color, 1 } } );
	widgets->toggle ( "dlight", values.dlight.enabled, { .expanded = &values.dlight.expanded, .colors = { &values.dlight_color, 1 } } );

	if ( widgets->begin_children ( "dlight_children", values.dlight.expanded ) )
	{
		widgets->slider ( "radius", values.dlight_radius, 0.0f, 100.0f, "%.0f" );
		widgets->end_children ( );
	}

	widgets->end_group ( );
}

auto c_players_page::draw_layer ( std::string_view label, chams_layer_t& layer ) -> void
{
	widgets->toggle ( label, layer.state.enabled, { .expanded = &layer.state.expanded, .colors = { &layer.color, 1 } } );

	const auto children = std::string{ label } + "_children";
	if ( !widgets->begin_children ( children, layer.state.expanded ) )
	{
		return;
	}

	this->draw_material ( layer );

	widgets->end_children ( );
}

auto c_players_page::draw_material ( chams_layer_t& layer ) -> void
{
	widgets->combo ( "material", layer.material, player_options::materials );

	switch ( static_cast< e_material > ( layer.material ) )
	{
		case e_material::standard:
		{
			widgets->slider ( "metalness", layer.metalness, 0.0f, 100.0f, "%.0f" );
			widgets->combo ( "finish", layer.finish, player_options::finishes );
			break;
		}
		case e_material::flat:
		{
			widgets->slider ( "bloom", layer.bloom, 0.0f, 100.0f, "%.0f" );
			break;
		}
		case e_material::glow:
		{
			widgets->slider ( "glow", layer.glow, 0.0f, 100.0f, "%.0f" );
			widgets->slider ( "fresnel", layer.fresnel, 0.0f, 100.0f, "%.0f" );
			widgets->slider ( "speed", layer.speed, 0.0f, 100.0f, "%.0f" );
			widgets->slider ( "density", layer.density, 0.0f, 100.0f, "%.0f" );
			widgets->combo ( "pattern", layer.pattern, player_options::patterns );
			break;
		}
		case e_material::pearlescent:
		{
			widgets->slider ( "fresnel", layer.fresnel, 0.0f, 100.0f, "%.0f" );
			widgets->slider ( "pearlescent", layer.pearlescent, 0.0f, 100.0f, "%.0f" );
			widgets->slider ( "hue", layer.hue, 0.0f, 100.0f, "%.0f" );
			widgets->slider ( "prism", layer.prism, 0.0f, 100.0f, "%.0f" );
			break;
		}
		case e_material::chroma:
		{
			widgets->combo ( "pattern", layer.pattern, player_options::patterns );
			break;
		}
		default:
		{
			break;
		}
	}
}
