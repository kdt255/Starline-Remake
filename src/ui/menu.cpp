#include "menu.hpp"

struct navigation_item_t
{
	std::string_view name{ };
	e_icon icon{ };
	float icon_width{ };
	float icon_offset{ };
};

namespace menu_items
{
	constexpr auto navigation = std::array< navigation_item_t, 6 >
	{
		navigation_item_t{ "aimbot", e_icon::aimbot, 16.2f },
		navigation_item_t{ "players", e_icon::players, 19.4f },
		navigation_item_t{ "visuals", e_icon::visuals, 17.0f, 0.6f },
		navigation_item_t{ "changer", e_icon::changer, 16.8f },
		navigation_item_t{ "misc", e_icon::misc, 18.6f },
		navigation_item_t{ "scripts", e_icon::scripts, 17.4f, 0.9f }
	};

	constexpr auto weapons = std::array< std::string_view, 7 >{ "shared", "pistols", "smgs", "rifles", "snipers", "shotguns", "heavy" };
	constexpr auto aimbot_sections = std::array< std::string_view, 2 >{ "aimbot", "assist" };
	constexpr auto player_sections = std::array< std::string_view, 4 >{ "enemies", "teammates", "local", "list" };
}

auto c_menu::render ( float scale ) -> void
{
	constexpr auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav;

	canvas->begin_frame ( ImVec2{ 0.0f, 0.0f }, scale );

	ImGui::SetNextWindowPos ( ImVec2{ 0.0f, 0.0f } );
	ImGui::SetNextWindowSize ( ImGui::GetIO ( ).DisplaySize );

	ImGui::PushStyleVar ( ImGuiStyleVar_WindowPadding, ImVec2{ 0.0f, 0.0f } );
	ImGui::PushStyleVar ( ImGuiStyleVar_WindowBorderSize, 0.0f );

	ImGui::Begin ( "##menu", nullptr, flags );

	ImGui::PopStyleVar ( 2 );

	canvas->attach ( ImGui::GetWindowDrawList ( ) );

	this->draw_background ( );

	this->draw_content ( );

	this->draw_header ( );

	this->draw_footer ( );

	canvas->stroke ( rect_t{ 0.0f, 0.0f, layout::window_width, layout::window_height }, theme::window_border, layout::window_rounding );

	popups->render ( );

	ImGui::End ( );
}

auto c_menu::take_drag_request ( ) -> bool
{
	return std::exchange ( this->drag_requested, false );
}

auto c_menu::select_page ( e_page value ) -> void
{
	if ( this->page == value )
	{
		return;
	}

	this->page = value;
	this->restart_transition ( );
}

auto c_menu::draw_background ( ) -> void
{
	const auto window = rect_t{ 0.0f, 0.0f, layout::window_width, layout::window_height };
	const auto footer = rect_t{ 0.0f, layout::footer_top, window.width, window.height - layout::footer_top };

	canvas->fill ( window, theme::window, layout::window_rounding );
	canvas->fill ( rect_t{ 0.0f, 0.0f, window.width, layout::header_height }, theme::header, layout::window_rounding, pp::Corner_TL | pp::Corner_TR );
	canvas->fill ( footer, theme::footer, layout::window_rounding, pp::Corner_BL | pp::Corner_BR );
}

auto c_menu::draw_header ( ) -> void
{
	canvas->text ( text_styles::brand, 17.0f, 39.5f, "kdt255", theme::accent );

	canvas->vertical_line ( 110.0f, 1.0f, layout::header_height, theme::border );
	canvas->vertical_line ( 667.0f, 1.0f, layout::header_height, theme::border );

	this->draw_navigation ( );

	this->draw_tools ( );

	this->draw_accent_line ( layout::header_height );

	const auto header = rect_t{ 0.0f, 0.0f, layout::window_width, layout::header_height };

	if ( ImGui::IsMouseClicked ( ImGuiMouseButton_Left ) && interaction->is_hovering ( header ) && !ImGui::IsAnyItemHovered ( ) )
	{
		this->drag_requested = true;
	}
}

auto c_menu::draw_navigation ( ) -> void
{
	constexpr auto gap = 27.0f;

	auto x = 130.0f;

	for ( std::size_t index = 0; index < menu_items::navigation.size ( ); index++ )
	{
		const auto& item = menu_items::navigation[ index ];
		const auto width = canvas->get_text_width ( text_styles::nav, item.name );
		const auto region = interaction->region ( item.name, rect_t{ x - gap * 0.5f, 1.0f, width + gap, layout::header_height - 1.0f } );

		if ( region.clicked )
		{
			this->select_page ( static_cast< e_page > ( index ) );
		}

		const auto selected = static_cast< std::size_t > ( this->page ) == index;
		const auto active = animator->approach ( region.id, e_channel::active, selected ? 1.0f : 0.0f );
		const auto text_color = c_canvas::mix ( c_canvas::mix ( theme::text_nav, theme::text, region.hover * 0.6f ), theme::accent, active );
		const auto icon_color = c_canvas::mix ( c_canvas::mix ( theme::icon_nav, theme::text, region.hover * 0.6f ), theme::accent, active );

		canvas->icon ( item.icon, x + width * 0.5f - 0.6f, 25.4f + item.icon_offset, item.icon_width, icon_color );
		canvas->text ( selected ? text_styles::nav_active : text_styles::nav, x, 51.0f, item.name, text_color );

		x += width + gap;
	}
}

auto c_menu::draw_tools ( ) -> void
{
	this->draw_tool ( "search", e_icon::search, 698.0f, 35.2f, 16.4f );

	this->draw_tool ( "save", e_icon::save, 735.6f, 35.9f, 16.6f );

	canvas->profile_picture ( 773.0f, 35.0f, 14.5f );
}

auto c_menu::draw_tool ( std::string_view name, e_icon icon, float x, float y, float width ) -> void
{
	const auto region = interaction->region ( name, rect_t{ x - 13.0f, y - 13.0f, 26.0f, 26.0f } );

	canvas->icon ( icon, x, y, width, c_canvas::mix ( theme::icon_tool, theme::accent, region.hover ) );
}

auto c_menu::draw_weapon_bar ( ) -> void
{
	constexpr auto before = 14.5f;
	constexpr auto after = 12.9f;
	constexpr auto baseline = 91.4f;

	const auto bar = rect_t{ 0.0f, layout::header_height, layout::window_width, layout::sub_bar_height };

	canvas->fill ( bar, theme::sub_bar );
	canvas->horizontal_line ( 0.0f, bar.width, bar.bottom ( ) - 1.0f, theme::border );

	auto x = 31.5f;

	for ( std::size_t index = 0; index < menu_items::weapons.size ( ); index++ )
	{
		const auto& name = menu_items::weapons[ index ];
		const auto shared = index == 0;
		const auto selected = this->weapon == index;
		const auto& style = shared ? text_styles::tab_active : text_styles::tab;
		const auto width = canvas->get_text_width ( style, name );
		const auto left = shared ? 8.0f : x - before;
		const auto region = interaction->region ( name, rect_t{ left, bar.y, x + width + after - left, bar.height } );

		if ( region.clicked && !selected )
		{
			this->weapon = index;
			this->restart_transition ( );
		}

		const auto active = animator->approach ( region.id, e_channel::active, selected ? 1.0f : 0.0f );
		const auto color = c_canvas::mix ( c_canvas::mix ( theme::text_tab, theme::text, region.hover * 0.6f ), theme::accent, active );

		canvas->text ( style, x, baseline, name, color );

		if ( shared )
		{
			canvas->icon ( e_icon::layers, 18.8f, 86.8f, 10.0f, color );
			canvas->icon ( e_icon::branch, 104.2f, 86.3f, 12.4f, theme::icon_tool );

			x = 120.0f;
			continue;
		}

		x += width + after;

		if ( index + 1 < menu_items::weapons.size ( ) )
		{
			canvas->vertical_line ( x, 80.0f, 93.0f, theme::border );
		}

		x += before;
	}

	this->draw_weapon_actions ( );
}

auto c_menu::draw_weapon_actions ( ) -> void
{
	canvas->vertical_line ( 712.0f, 77.0f, 97.0f, theme::border );

	this->draw_tool ( "add", e_icon::plus, 731.5f, 87.2f, 10.2f );

	const auto reset = interaction->region ( "reset", rect_t{ 747.0f, 76.0f, 20.0f, 20.0f } );

	if ( reset.clicked )
	{
		settings->aimbot[ this->weapon ] = aimbot_settings_t{ };
		popups->close ( );
	}

	canvas->icon ( e_icon::reset, 757.4f, 86.6f, 11.4f, c_canvas::mix ( theme::text_disabled, theme::accent, reset.hover ) );

	const auto help = interaction->region ( "help", rect_t{ 772.0f, 76.0f, 20.0f, 20.0f } );

	canvas->text ( text_styles::hint_large, 778.2f, 91.4f, "?", c_canvas::mix ( IM_COL32 ( 138, 138, 138, 255 ), theme::accent, help.hover ) );
}

auto c_menu::draw_content ( ) -> void
{
	this->content_opacity += ( 1.0f - this->content_opacity ) * ( 1.0f - std::exp ( -18.0f * ImGui::GetIO ( ).DeltaTime ) );

	const auto section = this->sections[ static_cast< std::size_t > ( this->page ) ];

	ImGui::PushID ( static_cast< std::int32_t > ( this->page ) );
	ImGui::PushID ( static_cast< std::int32_t > ( section ) );

	if ( this->page == e_page::aimbot )
	{
		canvas->set_opacity ( this->content_opacity );

		if ( section == 0 )
		{
			ImGui::PushID ( static_cast< std::int32_t > ( this->weapon ) );
			aimbot_page->render ( settings->aimbot[ this->weapon ], layout::header_height + layout::sub_bar_height );
			ImGui::PopID ( );
		}

		canvas->set_opacity ( 1.0f );

		this->draw_weapon_bar ( );
	}
	else if ( this->page == e_page::players && section < settings->players.size ( ) )
	{
		canvas->set_opacity ( this->content_opacity );

		players_page->render ( settings->players[ section ], layout::header_height + 1.0f );

		canvas->set_opacity ( 1.0f );
	}

	ImGui::PopID ( );
	ImGui::PopID ( );
}

auto c_menu::draw_footer ( ) -> void
{
	this->draw_accent_line ( layout::footer_top );

	const auto items = this->get_sections ( );
	if ( items.empty ( ) )
	{
		return;
	}

	const auto width = layout::window_width / static_cast< float > ( items.size ( ) );

	ImGui::PushID ( "footer" );
	ImGui::PushID ( static_cast< std::int32_t > ( this->page ) );

	for ( std::size_t index = 0; index < items.size ( ); index++ )
	{
		auto& section = this->sections[ static_cast< std::size_t > ( this->page ) ];
		const auto area = rect_t{ width * static_cast< float > ( index ), layout::footer_top + 1.0f, width, layout::window_height - layout::footer_top - 1.0f };
		const auto region = interaction->region ( items[ index ], area );

		if ( region.clicked && section != index )
		{
			section = index;
			this->restart_transition ( );
		}

		const auto selected = section == index;
		const auto active = animator->approach ( region.id, e_channel::active, selected ? 1.0f : 0.0f );
		const auto color = c_canvas::mix ( c_canvas::mix ( theme::text_footer, theme::text, region.hover * 0.5f ), theme::accent, active );

		canvas->text_centered ( selected ? text_styles::footer_active : text_styles::footer, area.center_x ( ), 550.0f, items[ index ], color );
	}

	ImGui::PopID ( );
	ImGui::PopID ( );
}

auto c_menu::draw_accent_line ( float y ) -> void
{
	const auto area = rect_t{ 0.0f, y, layout::window_width, 1.0f };
	const auto gray = std::array< pp::GradientStop, 3 >{ pp::GradientStop{ 0.0f, IM_COL32 ( 255, 255, 255, 0 ) }, pp::GradientStop{ 0.5f, IM_COL32 ( 255, 255, 255, 60 ) }, pp::GradientStop{ 1.0f, IM_COL32 ( 255, 255, 255, 0 ) } };
	const auto tint = std::array< pp::GradientStop, 3 >{ pp::GradientStop{ 0.0f, c_canvas::fade ( theme::accent, 0.0f ) }, pp::GradientStop{ 0.5f, c_canvas::fade ( theme::accent, 0.8f ) }, pp::GradientStop{ 1.0f, c_canvas::fade ( theme::accent, 0.0f ) } };

	canvas->gradient ( area, 90.0f, gray );
	canvas->gradient ( rect_t{ 130.0f, y, 540.0f, 1.0f }, 90.0f, tint );
}

auto c_menu::get_sections ( ) -> std::span< const std::string_view >
{
	switch ( this->page )
	{
		case e_page::aimbot:
		{
			return menu_items::aimbot_sections;
		}
		case e_page::players:
		{
			return menu_items::player_sections;
		}
		default:
		{
			return { };
		}
	}
}

auto c_menu::restart_transition ( ) -> void
{
	this->content_opacity = 0.0f;

	popups->close ( );
}
