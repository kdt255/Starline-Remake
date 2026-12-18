#include "popups.hpp"

auto selection_t::is_selected ( std::size_t index ) const -> bool
{
	if ( this->single )
	{
		return static_cast< std::size_t > ( *this->single ) == index;
	}

	return index < this->multiple.size ( ) && this->multiple[ index ];
}

auto selection_t::select ( std::size_t index ) const -> void
{
	if ( this->single )
	{
		*this->single = static_cast< std::int32_t > ( index );
	}
	else if ( index < this->multiple.size ( ) )
	{
		this->multiple[ index ] = !this->multiple[ index ];
	}
}

auto selection_t::describe ( ) const -> std::string
{
	std::string result;

	for ( std::size_t index = 0; index < this->options.size ( ); index++ )
	{
		if ( !this->is_selected ( index ) )
		{
			continue;
		}

		if ( !result.empty ( ) )
		{
			result += ", ";
		}

		result += this->options[ index ];
	}

	return result.empty ( ) ? std::string{ "none" } : result;
}

auto c_dropdown::toggle ( ImGuiID id, const selection_t& value, const dropdown_anchor_t& position ) -> void
{
	if ( this->is_open ( id ) )
	{
		this->close ( );
		return;
	}

	this->owner = id;
	this->opened = true;
	this->tracked = true;
	this->progress = 0.0f;
	this->selection = value;
	this->anchor = position;
}

auto c_dropdown::track ( ImGuiID id, const dropdown_anchor_t& position ) -> void
{
	if ( this->owner != id )
	{
		return;
	}

	this->anchor = position;
	this->tracked = true;
}

auto c_dropdown::is_open ( ImGuiID id ) -> bool
{
	return this->opened && this->owner == id;
}

auto c_dropdown::close ( ) -> void
{
	this->opened = false;
}

auto c_dropdown::render ( ) -> void
{
	if ( !this->tracked )
	{
		this->opened = false;
		this->progress = 0.0f;
	}

	this->tracked = false;
	this->progress += ( ( this->opened ? 1.0f : 0.0f ) - this->progress ) * ( 1.0f - std::exp ( -24.0f * ImGui::GetIO ( ).DeltaTime ) );

	if ( !this->opened && this->progress < 0.02f )
	{
		this->owner = 0;
		this->progress = 0.0f;
		return;
	}

	const auto area = this->get_area ( );
	const auto mouse = canvas->get_mouse ( );

	if ( ImGui::IsMouseClicked ( ImGuiMouseButton_Left ) && !area.contains ( mouse ) && !this->anchor.row.contains ( mouse ) )
	{
		this->close ( );
	}

	canvas->set_opacity ( this->progress );

	const auto previous = popups->begin_window ( "##dropdown", area );

	this->draw_frame ( area, area.y < this->anchor.row.y );

	this->draw_options ( area );

	popups->end_window ( previous );

	canvas->set_opacity ( 1.0f );
}

auto c_dropdown::get_area ( ) -> rect_t
{
	constexpr auto edge_offset = 8.0f;

	auto width = 0.0f;

	for ( const auto& option : this->selection.options )
	{
		width = std::max ( width, canvas->get_text_width ( text_styles::value, option ) );
	}

	width += layout::inset * 2.0f;

	const auto height = 3.0f + layout::option_height * static_cast< float > ( this->selection.options.size ( ) );
	const auto below = this->anchor.row.bottom ( ) - 1.0f;
	const auto fits = below + height <= layout::window_height - 4.0f;

	return rect_t{ this->anchor.right - edge_offset - width, fits ? below : this->anchor.row.y - height + 1.0f, width, height };
}

auto c_dropdown::draw_frame ( const rect_t& area, bool above ) -> void
{
	const auto joint = above ? area.bottom ( ) - 1.0f : area.y;
	const auto transparent = c_canvas::fade ( theme::popup_border, 0.0f );
	const auto stops = std::array< pp::GradientStop, 2 >{ pp::GradientStop{ 0.0f, transparent }, pp::GradientStop{ 1.0f, theme::popup_border } };

	canvas->shadow ( area, 0.0f, 14.0f, 4.0f, IM_COL32 ( 0, 0, 0, 110 ) );
	canvas->fill ( area, theme::popup );

	canvas->vertical_line ( area.x, area.y, area.bottom ( ), theme::popup_border );
	canvas->vertical_line ( area.right ( ) - 1.0f, area.y, area.bottom ( ), theme::popup_border );
	canvas->horizontal_line ( area.x, area.right ( ), above ? area.y : area.bottom ( ) - 1.0f, theme::popup_border );

	canvas->gradient ( rect_t{ this->anchor.left, joint, area.x - this->anchor.left, 1.0f }, 90.0f, stops );
	canvas->horizontal_line ( area.right ( ) - 1.0f, this->anchor.right, joint, theme::popup_border );
}

auto c_dropdown::draw_options ( const rect_t& area ) -> void
{
	for ( std::size_t index = 0; index < this->selection.options.size ( ); index++ )
	{
		const auto y = area.y + 2.0f + layout::option_height * static_cast< float > ( index );
		const auto option = rect_t{ area.x + 1.0f, y, area.width - 2.0f, layout::option_height };

		ImGui::PushID ( static_cast< std::int32_t > ( index ) );
		const auto region = interaction->region ( "option", option );
		ImGui::PopID ( );

		if ( region.clicked && this->opened )
		{
			this->selection.select ( index );

			if ( this->selection.single )
			{
				this->close ( );
			}
		}

		const auto selected = this->selection.is_selected ( index );
		const auto idle = c_canvas::mix ( theme::text_option, theme::text_value_hover, region.hover );

		canvas->text ( selected ? text_styles::option_active : text_styles::value, area.x + layout::inset, y + 16.5f, this->selection.options[ index ], selected ? theme::accent : idle );
	}
}

auto c_color_picker::toggle ( ImGuiID id, color_setting_t& value, const rect_t& position ) -> void
{
	if ( this->is_open ( id ) )
	{
		this->close ( );
		return;
	}

	this->owner = id;
	this->opened = true;
	this->tracked = true;
	this->editing = false;
	this->progress = 0.0f;
	this->color = &value;
	this->anchor = position;

	this->load_components ( );
}

auto c_color_picker::track ( ImGuiID id, const rect_t& position ) -> void
{
	if ( this->owner != id )
	{
		return;
	}

	this->anchor = position;
	this->tracked = true;
}

auto c_color_picker::is_open ( ImGuiID id ) -> bool
{
	return this->opened && this->owner == id;
}

auto c_color_picker::close ( ) -> void
{
	this->opened = false;
}

auto c_color_picker::render ( ) -> void
{
	if ( !this->tracked )
	{
		this->opened = false;
		this->progress = 0.0f;
	}

	this->tracked = false;
	this->progress += ( ( this->opened ? 1.0f : 0.0f ) - this->progress ) * ( 1.0f - std::exp ( -20.0f * ImGui::GetIO ( ).DeltaTime ) );

	if ( !this->opened && this->progress < 0.02f )
	{
		this->owner = 0;
		this->color = nullptr;
		this->progress = 0.0f;
		return;
	}

	const auto area = this->get_area ( );
	const auto mouse = canvas->get_mouse ( );

	if ( ImGui::IsMouseClicked ( ImGuiMouseButton_Left ) && !area.contains ( mouse ) && !this->anchor.contains ( mouse ) )
	{
		this->close ( );
	}

	canvas->set_opacity ( this->progress );

	const auto previous = popups->begin_window ( "##color_picker", area );

	canvas->shadow ( area, 3.0f, 18.0f, 6.0f, IM_COL32 ( 0, 0, 0, 120 ) );
	canvas->fill ( area, theme::popup, 3.0f );
	canvas->stroke ( area, theme::border, 3.0f );

	this->draw_presets ( rect_t{ area.x + 265.0f, area.y + 11.0f, 20.0f, 155.0f } );

	this->draw_modes ( rect_t{ area.x + 11.0f, area.y + 208.0f, 274.0f, 22.0f } );

	this->draw_value ( rect_t{ area.x + 11.0f, area.y + 236.0f, 274.0f, 27.0f } );

	this->draw_alpha ( rect_t{ area.x + 11.0f, area.y + 190.0f, 274.0f, 11.0f } );

	this->draw_hue ( rect_t{ area.x + 11.0f, area.y + 174.0f, 274.0f, 11.0f } );

	this->draw_field ( rect_t{ area.x + 11.0f, area.y + 11.0f, 248.0f, 155.0f } );

	popups->end_window ( previous );

	canvas->set_opacity ( 1.0f );
}

auto c_color_picker::get_area ( ) -> rect_t
{
	constexpr auto width = 296.0f;
	constexpr auto height = 274.0f;
	constexpr auto margin = 6.0f;
	constexpr auto gap = 7.0f;

	const auto x = std::clamp ( this->anchor.center_x ( ) - width * 0.5f, margin, layout::window_width - width - margin );
	const auto below = this->anchor.bottom ( ) + gap;
	const auto y = below + height <= layout::window_height - margin ? below : std::max ( margin, this->anchor.y - height - gap );

	return rect_t{ std::floor ( x ), std::floor ( y ), width, height };
}

auto c_color_picker::load_components ( ) -> void
{
	ImGui::ColorConvertRGBtoHSV ( this->color->value.x, this->color->value.y, this->color->value.z, this->hue, this->saturation, this->brightness );
}

auto c_color_picker::store_components ( ) -> void
{
	ImGui::ColorConvertHSVtoRGB ( this->hue, this->saturation, this->brightness, this->color->value.x, this->color->value.y, this->color->value.z );
}

auto c_color_picker::draw_field ( const rect_t& area ) -> void
{
	const auto region = interaction->region ( "field", area, true );

	if ( region.held )
	{
		const auto mouse = canvas->get_mouse ( );

		this->saturation = std::clamp ( ( mouse.x - area.x ) / area.width, 0.0f, 1.0f );
		this->brightness = 1.0f - std::clamp ( ( mouse.y - area.y ) / area.height, 0.0f, 1.0f );

		this->store_components ( );
	}

	auto pure = ImVec4{ 0.0f, 0.0f, 0.0f, 1.0f };
	ImGui::ColorConvertHSVtoRGB ( this->hue, 1.0f, 1.0f, pure.x, pure.y, pure.z );

	const auto saturation_stops = std::array< pp::GradientStop, 2 >{ pp::GradientStop{ 0.0f, IM_COL32_WHITE }, pp::GradientStop{ 1.0f, ImGui::ColorConvertFloat4ToU32 ( pure ) } };
	const auto brightness_stops = std::array< pp::GradientStop, 2 >{ pp::GradientStop{ 0.0f, IM_COL32 ( 0, 0, 0, 0 ) }, pp::GradientStop{ 1.0f, IM_COL32_BLACK } };

	canvas->gradient ( area, 90.0f, saturation_stops, 2.0f );
	canvas->gradient ( area, 180.0f, brightness_stops, 2.0f );

	const auto x = area.x + area.width * this->saturation;
	const auto y = area.y + area.height * ( 1.0f - this->brightness );

	canvas->ring ( x, y, 5.0f, 2.8f, IM_COL32 ( 0, 0, 0, 90 ) );
	canvas->ring ( x, y, 4.8f, 1.7f, IM_COL32 ( 240, 240, 240, 255 ) );
}

auto c_color_picker::draw_hue ( const rect_t& area ) -> void
{
	constexpr auto stops = std::array< pp::GradientStop, 7 >
	{
		pp::GradientStop{ 0.0f, IM_COL32 ( 255, 0, 0, 255 ) },
		pp::GradientStop{ 1.0f / 6.0f, IM_COL32 ( 255, 255, 0, 255 ) },
		pp::GradientStop{ 2.0f / 6.0f, IM_COL32 ( 0, 255, 0, 255 ) },
		pp::GradientStop{ 3.0f / 6.0f, IM_COL32 ( 0, 255, 255, 255 ) },
		pp::GradientStop{ 4.0f / 6.0f, IM_COL32 ( 0, 0, 255, 255 ) },
		pp::GradientStop{ 5.0f / 6.0f, IM_COL32 ( 255, 0, 255, 255 ) },
		pp::GradientStop{ 1.0f, IM_COL32 ( 255, 0, 0, 255 ) }
	};

	const auto region = interaction->region ( "hue", area.expanded ( 2.0f ), true );

	if ( region.held )
	{
		this->hue = std::clamp ( ( canvas->get_mouse ( ).x - area.x ) / area.width, 0.0f, 1.0f );

		this->store_components ( );
	}

	canvas->gradient ( area, 90.0f, stops, 1.0f );

	this->draw_handle ( area.x + area.width * this->hue, area );
}

auto c_color_picker::draw_alpha ( const rect_t& area ) -> void
{
	const auto region = interaction->region ( "alpha", area.expanded ( 2.0f ), true );

	if ( region.held )
	{
		this->color->value.w = std::clamp ( ( canvas->get_mouse ( ).x - area.x ) / area.width, 0.0f, 1.0f );
	}

	auto opaque = this->color->value;
	opaque.w = 1.0f;

	auto transparent = opaque;
	transparent.w = 0.0f;

	const auto stops = std::array< pp::GradientStop, 2 >{ pp::GradientStop{ 0.0f, ImGui::ColorConvertFloat4ToU32 ( transparent ) }, pp::GradientStop{ 1.0f, ImGui::ColorConvertFloat4ToU32 ( opaque ) } };

	canvas->checkerboard ( area, 5.5f, IM_COL32 ( 27, 27, 27, 255 ), IM_COL32 ( 44, 44, 44, 255 ) );
	canvas->gradient ( area, 90.0f, stops );

	this->draw_handle ( area.x + area.width * this->color->value.w, area );
}

auto c_color_picker::draw_handle ( float x, const rect_t& area ) -> void
{
	const auto handle = rect_t{ x - 4.0f, area.y - 3.0f, 8.0f, area.height + 6.0f };

	canvas->fill ( handle, IM_COL32 ( 20, 20, 20, 110 ), 2.0f );
	canvas->stroke ( handle, IM_COL32 ( 128, 128, 128, 255 ), 2.0f );
}

auto c_color_picker::draw_modes ( const rect_t& area ) -> void
{
	constexpr auto names = std::array< std::string_view, 3 >{ "default", "rainbow", "pulse" };
	constexpr auto gap = 3.0f;

	const auto width = ( area.width - gap * 2.0f ) / 3.0f;

	for ( std::size_t index = 0; index < names.size ( ); index++ )
	{
		const auto button = rect_t{ area.x + ( width + gap ) * static_cast< float > ( index ), area.y, width, area.height };
		const auto region = interaction->region ( names[ index ], button );

		if ( region.clicked )
		{
			this->color->mode = static_cast< e_color_mode > ( index );
		}

		const auto selected = static_cast< std::size_t > ( this->color->mode ) == index;
		const auto active = animator->approach ( region.id, e_channel::active, selected ? 1.0f : 0.0f );
		const auto idle = c_canvas::mix ( IM_COL32 ( 114, 113, 116, 255 ), theme::text_value_hover, region.hover );

		canvas->fill ( button, c_canvas::mix ( IM_COL32 ( 27, 27, 27, 255 ), IM_COL32 ( 37, 45, 41, 255 ), active ), 2.0f );
		canvas->stroke ( button, c_canvas::mix ( theme::border, IM_COL32 ( 84, 122, 104, 255 ), active ), 2.0f );
		canvas->text_centered ( text_styles::chip, button.center_x ( ), button.y + 15.0f, names[ index ], c_canvas::mix ( idle, theme::accent, active ) );
	}
}

auto c_color_picker::draw_presets ( const rect_t& area ) -> void
{
	constexpr auto capacity = std::size_t{ 5 };
	constexpr auto spacing = 25.0f;

	const auto button = rect_t{ area.x, area.y, area.width, 20.0f };
	const auto add = interaction->region ( "add_preset", button );

	if ( add.clicked )
	{
		if ( this->presets.size ( ) == capacity )
		{
			this->presets.erase ( this->presets.begin ( ) );
		}

		this->presets.push_back ( this->color->value );
	}

	canvas->stroke ( button, c_canvas::mix ( theme::border, theme::popup_border, add.hover ), 2.0f );
	canvas->icon ( e_icon::plus, button.center_x ( ), button.center_y ( ), 9.0f, c_canvas::mix ( IM_COL32 ( 88, 88, 88, 255 ), theme::accent, add.hover ) );

	auto removed = this->presets.size ( );

	for ( std::size_t index = 0; index < this->presets.size ( ); index++ )
	{
		const auto swatch = rect_t{ area.x, area.y + spacing * static_cast< float > ( index + 1 ), area.width, 20.0f };

		ImGui::PushID ( static_cast< std::int32_t > ( index ) );
		const auto region = interaction->region ( "preset", swatch );
		ImGui::PopID ( );

		if ( region.clicked )
		{
			this->color->value = this->presets[ index ];
			this->load_components ( );
		}

		if ( region.right_clicked )
		{
			removed = index;
		}

		canvas->checkerboard ( swatch, 5.0f, IM_COL32 ( 27, 27, 27, 255 ), IM_COL32 ( 44, 44, 44, 255 ) );
		canvas->fill ( swatch, ImGui::ColorConvertFloat4ToU32 ( this->presets[ index ] ) );
		canvas->stroke ( swatch, c_canvas::mix ( theme::border, theme::popup_border, region.hover ) );
	}

	if ( removed < this->presets.size ( ) )
	{
		this->presets.erase ( this->presets.begin ( ) + static_cast< std::ptrdiff_t > ( removed ) );
	}
}

auto c_color_picker::draw_value ( const rect_t& area ) -> void
{
	const auto format = rect_t{ area.x, area.y, 41.5f, area.height };
	const auto input = rect_t{ area.x + 43.5f, area.y, 200.5f, area.height };
	const auto preview = rect_t{ area.right ( ) - 24.0f, area.y, 24.0f, area.height };
	const auto region = interaction->region ( "format", format );

	if ( region.clicked )
	{
		this->hexadecimal = !this->hexadecimal;
	}

	canvas->fill ( format, IM_COL32 ( 27, 27, 27, 255 ), 2.0f );
	canvas->stroke ( format, theme::border, 2.0f );
	canvas->text_centered ( text_styles::chip, format.center_x ( ), format.y + 17.5f, this->hexadecimal ? "hex" : "rgba", c_canvas::mix ( IM_COL32 ( 114, 114, 116, 255 ), theme::text_value_hover, region.hover ) );

	canvas->fill ( input, theme::field, 2.0f );
	canvas->stroke ( input, theme::border, 2.0f );

	if ( !this->editing )
	{
		const auto value = this->format_value ( );

		this->buffer.fill ( '\0' );
		std::copy_n ( value.begin ( ), std::min ( value.size ( ), this->buffer.size ( ) - 1 ), this->buffer.begin ( ) );
	}

	const auto bounds = canvas->to_device ( input );
	const auto font_size = fonts->get_pixel_size ( text_styles::input.size ) * canvas->get_scale ( );
	const auto padding = ImVec2{ 7.0f * canvas->get_scale ( ), ( bounds.GetHeight ( ) - font_size ) * 0.5f };

	ImGui::PushFont ( fonts->get ( text_styles::input.font ), font_size );
	ImGui::PushStyleVar ( ImGuiStyleVar_FramePadding, padding );
	ImGui::PushStyleVar ( ImGuiStyleVar_FrameBorderSize, 0.0f );
	ImGui::PushStyleVar ( ImGuiStyleVar_Alpha, this->progress );
	ImGui::PushStyleColor ( ImGuiCol_FrameBg, IM_COL32 ( 0, 0, 0, 0 ) );
	ImGui::PushStyleColor ( ImGuiCol_Text, IM_COL32 ( 182, 185, 191, 255 ) );
	ImGui::PushStyleColor ( ImGuiCol_TextSelectedBg, c_canvas::fade ( theme::accent_fill, 0.45f ) );
	ImGui::PushStyleColor ( ImGuiCol_NavCursor, IM_COL32 ( 0, 0, 0, 0 ) );

	ImGui::SetCursorScreenPos ( bounds.Min );
	ImGui::SetNextItemWidth ( bounds.GetWidth ( ) );

	if ( ImGui::InputText ( "##value", this->buffer.data ( ), this->buffer.size ( ), ImGuiInputTextFlags_AutoSelectAll ) )
	{
		this->parse_value ( );
	}

	this->editing = ImGui::IsItemActive ( );

	ImGui::PopStyleColor ( 4 );
	ImGui::PopStyleVar ( 3 );
	ImGui::PopFont ( );

	canvas->checkerboard ( preview, 5.0f, IM_COL32 ( 27, 27, 27, 255 ), IM_COL32 ( 46, 46, 46, 255 ) );
	canvas->fill ( preview, ImGui::ColorConvertFloat4ToU32 ( this->color->resolve ( ImGui::GetTime ( ) ) ) );
}

auto c_color_picker::format_value ( ) -> std::string
{
	const auto red = IM_F32_TO_INT8_SAT ( this->color->value.x );
	const auto green = IM_F32_TO_INT8_SAT ( this->color->value.y );
	const auto blue = IM_F32_TO_INT8_SAT ( this->color->value.z );
	const auto alpha = IM_F32_TO_INT8_SAT ( this->color->value.w );

	std::array< char, 32 > text{ };
	std::snprintf ( text.data ( ), text.size ( ), this->hexadecimal ? "#%02x%02x%02x%02x" : "%d, %d, %d, %d", red, green, blue, alpha );

	return std::string{ text.data ( ) };
}

auto c_color_picker::parse_value ( ) -> void
{
	std::array< std::uint32_t, 4 > components{ };

	const auto format = this->hexadecimal ? "#%2x%2x%2x%2x" : "%u , %u , %u , %u";
	const auto count = sscanf_s ( this->buffer.data ( ), format, &components[ 0 ], &components[ 1 ], &components[ 2 ], &components[ 3 ] );

	if ( count != static_cast< std::int32_t > ( components.size ( ) ) )
	{
		return;
	}

	const auto convert = [ ] ( std::uint32_t component ) -> float
	{
		return static_cast< float > ( std::min ( component, 255u ) ) / 255.0f;
	};

	this->color->value = ImVec4{ convert ( components[ 0 ] ), convert ( components[ 1 ] ), convert ( components[ 2 ] ), convert ( components[ 3 ] ) };

	this->load_components ( );
}

auto c_popups::close ( ) -> void
{
	this->dropdown.close ( );

	this->color_picker.close ( );
}

auto c_popups::render ( ) -> void
{
	if ( ImGui::IsKeyPressed ( ImGuiKey_Escape, false ) )
	{
		this->close ( );
	}

	this->color_picker.render ( );

	this->dropdown.render ( );
}

auto c_popups::begin_window ( const char* name, const rect_t& area ) -> ImDrawList*
{
	constexpr auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav;

	const auto bounds = canvas->to_device ( area );

	ImGui::SetNextWindowPos ( bounds.Min );
	ImGui::SetNextWindowSize ( bounds.GetSize ( ) );

	ImGui::PushStyleVar ( ImGuiStyleVar_WindowPadding, ImVec2{ 0.0f, 0.0f } );
	ImGui::PushStyleVar ( ImGuiStyleVar_WindowMinSize, ImVec2{ 1.0f, 1.0f } );
	ImGui::PushStyleVar ( ImGuiStyleVar_WindowBorderSize, 0.0f );

	ImGui::Begin ( name, nullptr, flags );

	ImGui::PopStyleVar ( 3 );

	ImGui::PushClipRect ( ImVec2{ 0.0f, 0.0f }, ImGui::GetIO ( ).DisplaySize, false );

	return canvas->attach ( ImGui::GetWindowDrawList ( ) );
}

auto c_popups::end_window ( ImDrawList* previous ) -> void
{
	ImGui::PopClipRect ( );

	ImGui::End ( );

	canvas->attach ( previous );
}
