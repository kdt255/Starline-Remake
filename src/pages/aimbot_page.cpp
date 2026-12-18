#include "aimbot_page.hpp"

namespace aimbot_options
{
	constexpr auto disablers = std::array< std::string_view, 4 >{ "flash", "smoke", "jump", "scope" };
	constexpr auto target_selection = std::array< std::string_view, 3 >{ "fov", "lowest health", "closest distance" };
	constexpr auto hitbox_selection = std::array< std::string_view, 2 >{ "closest", "priority" };
	constexpr auto fov_mode = std::array< std::string_view, 2 >{ "static", "dynamic" };
	constexpr auto hitgroups = std::array< std::string_view, 7 >{ "head", "chest", "stomach", "pelvis", "arms", "legs", "feet" };
}

auto c_aimbot_page::render ( aimbot_settings_t& values, float top ) -> void
{
	const auto height = layout::footer_top - 1.0f - top;

	widgets->begin_column ( "aimbot_left", rect_t{ layout::column_left, top, layout::column_width, height } );
	this->draw_general ( values );
	this->draw_targeting ( values );
	widgets->end_column ( );

	widgets->begin_column ( "aimbot_right", rect_t{ layout::column_right, top, layout::column_width, height } );
	this->draw_behavior ( values );
	this->draw_accuracy ( values );
	widgets->end_column ( );
}

auto c_aimbot_page::draw_general ( aimbot_settings_t& values ) -> void
{
	widgets->begin_group ( "general" );

	widgets->toggle ( "enabled", values.enabled.enabled, { .expanded = &values.enabled.expanded } );

	if ( widgets->begin_children ( "enabled_children", values.enabled.expanded ) )
	{
		widgets->toggle ( "draw fov", values.draw_fov, { .colors = { &values.fov_color, 1 } } );
		widgets->end_children ( );
	}

	widgets->multi_combo ( "disablers", values.disablers, aimbot_options::disablers );

	widgets->end_group ( );
}

auto c_aimbot_page::draw_targeting ( aimbot_settings_t& values ) -> void
{
	widgets->begin_group ( "targeting" );

	widgets->combo ( "target selection", values.target_selection, aimbot_options::target_selection );
	widgets->combo ( "hitbox selection", values.hitbox_selection, aimbot_options::hitbox_selection );
	widgets->combo ( "fov mode", values.fov_mode, aimbot_options::fov_mode );
	widgets->slider ( "max fov", values.max_fov, 0.0f, 180.0f, "%.2f" );
	widgets->slider ( "deadzone", values.deadzone, 0.0f, 10.0f, "%.2f" );
	widgets->toggle ( "follow recoil", values.follow_recoil );
	widgets->multi_combo ( "hitgroups", values.hitgroups, aimbot_options::hitgroups );
	widgets->toggle ( "multipoint", values.multipoint.enabled, { .expanded = &values.multipoint.expanded } );

	if ( widgets->begin_children ( "multipoint_children", values.multipoint.expanded ) )
	{
		widgets->slider ( "scale", values.multipoint_scale, 0.0f, 100.0f, "%.0f%%" );
		widgets->end_children ( );
	}

	widgets->end_group ( );
}

auto c_aimbot_page::draw_behavior ( aimbot_settings_t& values ) -> void
{
	widgets->begin_group ( "behavior" );

	widgets->toggle ( "smoothing", values.smoothing.enabled, { .expanded = &values.smoothing.expanded } );

	if ( widgets->begin_children ( "smoothing_children", values.smoothing.expanded ) )
	{
		widgets->slider ( "amount", values.smoothing_amount, 0.0f, 100.0f, "%.0f%%" );
		widgets->end_children ( );
	}

	widgets->toggle ( "guided", values.guided.enabled, { .expanded = &values.guided.expanded, .hint = "?" } );

	if ( widgets->begin_children ( "guided_children", values.guided.expanded ) )
	{
		widgets->slider ( "strength", values.guided_strength, 0.0f, 100.0f, "%.0f%%" );
		widgets->end_children ( );
	}

	widgets->slider ( "switch delay", values.switch_delay, 0.0f, 1000.0f, "%.0fms" );
	widgets->slider ( "visible delay", values.visible_delay, 0.0f, 1000.0f, "%.0fms" );
	widgets->slider ( "mouse override", values.mouse_override, 0.0f, 100.0f, "%.0f%%" );
	widgets->toggle ( "require mouse movement", values.require_mouse_movement );

	widgets->end_group ( );
}

auto c_aimbot_page::draw_accuracy ( aimbot_settings_t& values ) -> void
{
	widgets->begin_group ( "accuracy" );

	widgets->toggle ( "auto wall", values.auto_wall );
	widgets->slider ( "min damage", values.min_damage, 0.0f, 100.0f, "%.0f" );
	widgets->toggle ( "force baim", values.force_baim );
	widgets->toggle ( "baim if lethal", values.baim_if_lethal );
	widgets->toggle ( "auto scope", values.auto_scope );

	widgets->end_group ( );
}
