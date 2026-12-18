#pragma once

#include <external/includes.hpp>

enum class e_color_mode
{
	solid,
	rainbow,
	pulse
};

struct color_setting_t
{
	ImVec4 value{ 1.0f, 1.0f, 1.0f, 1.0f };
	ImVec4 secondary{ };
	bool split{ };
	e_color_mode mode{ };

public:
	auto resolve ( double time ) const -> ImVec4
	{
		auto result = this->value;

		if ( this->mode == e_color_mode::rainbow )
		{
			const auto hue = static_cast< float > ( std::fmod ( time * 0.2, 1.0 ) );

			ImGui::ColorConvertHSVtoRGB ( hue, 1.0f, 1.0f, result.x, result.y, result.z );
		}
		else if ( this->mode == e_color_mode::pulse )
		{
			result.w *= 0.675f + 0.325f * static_cast< float > ( std::cos ( time * 3.0 ) );
		}

		return result;
	}
};

constexpr auto make_color ( std::int32_t red, std::int32_t green, std::int32_t blue ) -> color_setting_t
{
	return color_setting_t{ ImVec4{ static_cast< float > ( red ) / 255.0f, static_cast< float > ( green ) / 255.0f, static_cast< float > ( blue ) / 255.0f, 1.0f } };
}

constexpr auto make_split_color ( std::int32_t red, std::int32_t green, std::int32_t blue ) -> color_setting_t
{
	auto result = make_color ( 46, 30, 22 );
	result.secondary = make_color ( red, green, blue ).value;
	result.split = true;

	return result;
}

struct toggle_setting_t
{
	bool enabled{ };
	bool expanded{ };
};

struct aimbot_settings_t
{
	toggle_setting_t enabled{ false, true };
	bool draw_fov{ };
	color_setting_t fov_color{ ImVec4{ 0.0f, 0.0f, 0.0f, 0.0f } };
	std::array< bool, 4 > disablers{ true, true, true, false };

	std::int32_t target_selection{ };
	std::int32_t hitbox_selection{ };
	std::int32_t fov_mode{ };
	float max_fov{ };
	float deadzone{ };
	bool follow_recoil{ };
	std::array< bool, 7 > hitgroups{ true, true, true, true, true, true, true };
	toggle_setting_t multipoint{ };
	float multipoint_scale{ 50.0f };

	toggle_setting_t smoothing{ };
	float smoothing_amount{ 20.0f };
	toggle_setting_t guided{ };
	float guided_strength{ 50.0f };
	float switch_delay{ };
	float visible_delay{ };
	float mouse_override{ 30.0f };
	bool require_mouse_movement{ };

	bool auto_wall{ };
	float min_damage{ };
	bool force_baim{ };
	bool baim_if_lethal{ };
	bool auto_scope{ };
};

struct chams_layer_t
{
	toggle_setting_t state{ };
	color_setting_t color{ };
	std::int32_t material{ };
	float metalness{ 42.0f };
	std::int32_t finish{ };
	float bloom{ 2.0f };
	float glow{ 30.0f };
	float fresnel{ 74.0f };
	float speed{ 50.0f };
	float density{ 50.0f };
	float pearlescent{ 63.0f };
	float hue{ 47.0f };
	float prism{ };
	std::int32_t pattern{ };
};

struct player_settings_t
{
	bool enabled{ true };
	bool only_visible{ };
	bool only_audible{ };
	bool disable_animations{ };
	bool bounding_box{ };
	color_setting_t bounding_box_color{ };
	bool name{ true };
	color_setting_t name_color{ make_color ( 143, 92, 51 ) };
	bool avatar{ };
	bool weapon_name{ true };
	color_setting_t weapon_name_color{ };
	bool weapon_icon{ true };
	color_setting_t weapon_icon_color{ make_color ( 200, 200, 204 ) };
	bool skeleton{ };
	color_setting_t skeleton_color{ };
	bool visualize_aimbot{ };
	std::array< color_setting_t, 2 > visualize_aimbot_colors{ make_color ( 96, 96, 98 ), make_color ( 186, 48, 52 ) };
	bool health_bar{ true };
	color_setting_t health_bar_color{ make_split_color ( 198, 118, 56 ) };
	bool ammo_bar{ };
	color_setting_t ammo_bar_color{ make_split_color ( 198, 118, 56 ) };
	std::array< bool, 6 > flags{ true, true, true, true, false, false };
	toggle_setting_t sounds{ };
	color_setting_t sounds_color{ };
	float sounds_duration{ 50.0f };
	toggle_setting_t offscreen_arrows{ true, false };
	color_setting_t offscreen_arrows_color{ make_color ( 224, 136, 70 ) };
	float offscreen_arrows_size{ 40.0f };

	bool remove_ragdolls{ };
	chams_layer_t visible{ toggle_setting_t{ true, true }, make_color ( 140, 166, 220 ) };
	chams_layer_t invisible{ toggle_setting_t{ true, false }, make_color ( 0, 0, 0 ) };
	chams_layer_t overlay{ toggle_setting_t{ true, false }, make_color ( 58, 46, 42 ) };
	chams_layer_t ragdoll{ toggle_setting_t{ false, false }, make_color ( 224, 136, 70 ) };
	chams_layer_t backtrack{ toggle_setting_t{ true, false }, make_color ( 74, 44, 28 ) };
	chams_layer_t on_hit{ toggle_setting_t{ true, false }, make_color ( 130, 80, 46 ) };
	bool glow{ true };
	color_setting_t glow_color{ make_color ( 58, 46, 42 ) };
	toggle_setting_t dlight{ };
	color_setting_t dlight_color{ };
	float dlight_radius{ 50.0f };
};

class c_settings
{
public:
	std::array< aimbot_settings_t, 7 > aimbot{ };
	std::array< player_settings_t, 2 > players{ };
};

inline auto settings = std::make_shared< c_settings > ( );
