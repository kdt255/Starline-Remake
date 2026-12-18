#include "widgets.hpp"

auto c_widgets::begin_column ( std::string_view name, const rect_t& view ) -> void
{
	const auto id = ImGui::GetCurrentWindow ( )->GetID ( name.data ( ), name.data ( ) + name.size ( ) );

	this->column = &this->columns[ id ];
	this->column->id = id;
	this->column->view = view;

	const auto limit = std::max ( 0.0f, this->column->content - view.height );
	const auto wheel = ImGui::GetIO ( ).MouseWheel;

	if ( wheel != 0.0f && interaction->is_hovering ( view ) )
	{
		constexpr auto step = 58.0f;

		this->column->target -= wheel * step;
	}

	this->column->target = std::clamp ( this->column->target, 0.0f, limit );

	const auto scroll = animator->approach ( id, e_channel::scroll, this->column->target, 18.0f );

	this->content_top = view.y - scroll;
	this->cursor = this->content_top + layout::column_padding;
	this->indent = 0.0f;

	canvas->push_clip ( view );
	ImGui::PushOverrideID ( id );
}

auto c_widgets::end_column ( ) -> void
{
	this->column->content = this->cursor - layout::group_gap + layout::column_padding - this->content_top;

	this->draw_edge_fades ( );

	ImGui::PopID ( );
	canvas->pop_clip ( );

	this->column = nullptr;
}

auto c_widgets::begin_group ( std::string_view title ) -> void
{
	ImGui::PushID ( title.data ( ), title.data ( ) + title.size ( ) );

	this->group_top = this->cursor;
	this->cursor += layout::group_header;

	canvas->split_layers ( );

	canvas->text ( text_styles::title, this->column->view.x + layout::inset, this->group_top + 19.0f, title, theme::text_title );
}

auto c_widgets::end_group ( ) -> void
{
	const auto& view = this->column->view;
	const auto area = rect_t{ view.x, this->group_top, view.width, this->cursor + 1.0f - this->group_top };
	const auto header = rect_t{ area.x, area.y, area.width, layout::group_header };

	canvas->select_layer ( 0 );
	canvas->fill ( area, theme::group_body, layout::group_rounding );
	canvas->fill ( header, theme::group_header, layout::group_rounding, pp::Corner_TL | pp::Corner_TR );
	canvas->horizontal_line ( area.x, area.right ( ), header.bottom ( ) - 1.0f, theme::border );
	canvas->select_layer ( 1 );
	canvas->stroke ( area, theme::border, layout::group_rounding );
	canvas->merge_layers ( );

	this->cursor = area.bottom ( ) + layout::group_gap;

	ImGui::PopID ( );
}

auto c_widgets::begin_children ( std::string_view name, bool expanded ) -> bool
{
	const auto id = ImGui::GetCurrentWindow ( )->GetID ( name.data ( ), name.data ( ) + name.size ( ) );
	const auto progress = animator->approach ( id, e_channel::expand, expanded ? 1.0f : 0.0f, 18.0f );

	if ( progress <= 0.0f )
	{
		return false;
	}

	this->children.id = id;
	this->children.top = this->cursor;
	this->children.progress = progress;
	this->children.ticks.clear ( );
	this->indent = layout::child_indent;

	const auto& view = this->column->view;
	const auto height = progress < 1.0f ? this->children_heights[ id ] * progress : layout::window_height;

	canvas->push_clip ( rect_t{ view.x, this->cursor, view.width, height } );
	ImGui::PushOverrideID ( id );

	return true;
}

auto c_widgets::end_children ( ) -> void
{
	const auto height = this->cursor + layout::child_padding - this->children.top;

	this->draw_tree ( );

	ImGui::PopID ( );
	canvas->pop_clip ( );

	this->children_heights[ this->children.id ] = height;
	this->cursor = this->children.top + height * this->children.progress;
	this->indent = 0.0f;
}

auto c_widgets::toggle ( std::string_view label, bool& value, const row_options_t& options ) -> bool
{
	auto row = this->begin_row ( label, layout::row_height );

	auto handled = false;

	for ( std::size_t index = 0; index < options.colors.size ( ); index++ )
	{
		const auto position = options.colors.size ( ) - 1 - index;

		handled |= this->draw_color_button ( row, options.colors[ position ], index );
	}

	this->draw_label ( row, label, 19.6f );

	if ( options.expanded )
	{
		const auto expander = rect_t{ row.area.x, row.area.y, row.label_end + 24.0f - row.area.x, row.area.height };
		const auto over_expander = expander.contains ( canvas->get_mouse ( ) );

		if ( row.region.clicked && !handled && over_expander )
		{
			*options.expanded = !*options.expanded;
			handled = true;
		}

		this->draw_expander ( row, *options.expanded );
	}

	if ( !options.hint.empty ( ) )
	{
		canvas->text ( text_styles::hint, row.area.right ( ) - layout::inset - layout::check_size - 20.0f, row.area.y + 17.5f, options.hint, IM_COL32 ( 120, 120, 120, 255 ) );
	}

	const auto changed = row.region.clicked && !handled;

	if ( changed )
	{
		value = !value;
	}

	this->draw_check_box ( row, value );

	return changed;
}

auto c_widgets::slider ( std::string_view label, float& value, float minimum, float maximum, const char* format ) -> bool
{
	auto row = this->begin_row ( label, layout::slider_height );

	this->draw_label ( row, label, 17.5f );

	const auto left = row.area.x + layout::inset + this->indent;
	const auto track = rect_t{ left, row.area.y + 26.0f, row.area.right ( ) - layout::inset - left, 6.0f };
	const auto previous = value;

	if ( row.region.held )
	{
		const auto amount = std::clamp ( ( canvas->get_mouse ( ).x - track.x ) / track.width, 0.0f, 1.0f );

		value = minimum + ( maximum - minimum ) * amount;
	}

	const auto amount = std::clamp ( ( value - minimum ) / ( maximum - minimum ), 0.0f, 1.0f );
	const auto shown = animator->approach ( row.region.id, e_channel::value, amount, 30.0f );

	canvas->fill ( track, theme::track, 2.0f );

	if ( shown > 0.0f )
	{
		const auto fill = rect_t{ track.x, track.y, track.width * shown, track.height };
		const auto corners = shown < 1.0f ? pp::Corner_TL | pp::Corner_BL : pp::Corner_All;

		canvas->fill ( fill, theme::accent_fill, 2.0f, corners );
	}

	std::array< char, 32 > text{ };
	std::snprintf ( text.data ( ), text.size ( ), format, value );

	canvas->text_right ( text_styles::number, row.area.right ( ) - layout::inset, row.area.y + 17.5f, text.data ( ), c_canvas::mix ( theme::text_value, theme::text_value_hover, row.region.hover ) );

	return value != previous;
}

auto c_widgets::combo ( std::string_view label, std::int32_t& value, std::span< const std::string_view > options ) -> void
{
	this->draw_selection ( label, selection_t{ options, &value, { } } );
}

auto c_widgets::multi_combo ( std::string_view label, std::span< bool > values, std::span< const std::string_view > options ) -> void
{
	this->draw_selection ( label, selection_t{ options, nullptr, values } );
}

auto c_widgets::begin_row ( std::string_view label, float height ) -> row_t
{
	const auto& view = this->column->view;

	auto row = row_t{ };
	row.area = rect_t{ view.x, this->cursor, view.width, height };

	ImGui::SetNextItemAllowOverlap ( );
	row.region = interaction->region ( label, row.area );
	row.region.hover = animator->approach ( row.region.id, e_channel::fade, row.region.held || interaction->is_hovering ( row.area ) ? 1.0f : 0.0f );

	canvas->fill ( rect_t{ row.area.x + 1.0f, row.area.y, row.area.width - 2.0f, row.area.height }, c_canvas::fade ( theme::row_hover, row.region.hover ) );

	if ( this->indent > 0.0f )
	{
		this->children.ticks.push_back ( row.area.y + std::floor ( height * 0.5f ) );
	}

	this->cursor += height;

	return row;
}

auto c_widgets::draw_label ( row_t& row, std::string_view label, float baseline ) -> void
{
	const auto x = row.area.x + layout::inset + this->indent;

	canvas->text ( text_styles::body, x, row.area.y + baseline, label, theme::text );

	row.label_end = x + canvas->get_text_width ( text_styles::body, label );
}

auto c_widgets::draw_expander ( const row_t& row, bool expanded ) -> void
{
	const auto y = row.area.y + 13.8f;

	if ( expanded )
	{
		canvas->chevron ( e_direction::down, row.label_end + 12.5f, y + 0.3f, 7.8f, 1.4f, c_canvas::mix ( theme::icon_chevron, theme::accent_chevron, row.region.hover ) );
		return;
	}

	canvas->chevron ( e_direction::right, row.label_end + 12.0f, y, 8.0f, 1.8f, theme::accent_chevron );
}

auto c_widgets::draw_check_box ( const row_t& row, bool value ) -> void
{
	const auto area = rect_t{ row.area.right ( ) - layout::inset - layout::check_size, row.area.y + 6.0f, layout::check_size, layout::check_size };
	const auto active = animator->approach ( row.region.id, e_channel::active, value ? 1.0f : 0.0f, 28.0f );
	const auto highlight = c_canvas::mix ( theme::box_border, theme::accent_fill, row.region.hover );
	const auto stops = std::array< pp::GradientStop, 2 >
	{
		pp::GradientStop{ 0.0f, c_canvas::mix ( theme::box_top, theme::check_top, active ) },
		pp::GradientStop{ 1.0f, c_canvas::mix ( theme::box_bottom, theme::check_bottom, active ) }
	};

	canvas->gradient ( area, 180.0f, stops, 2.0f );
	canvas->stroke ( area, c_canvas::mix ( highlight, c_canvas::fade ( theme::check_bottom, 0.45f ), active ), 2.0f );

	if ( active > 0.0f )
	{
		canvas->check_mark ( area.center_x ( ), area.center_y ( ), c_canvas::fade ( theme::check_mark, active ) );
	}
}

auto c_widgets::draw_color_button ( const row_t& row, color_setting_t& color, std::size_t index ) -> bool
{
	constexpr auto spacing = 22.5f;

	const auto x = row.area.right ( ) - layout::inset - layout::check_size - 11.0f - spacing * static_cast< float > ( index );
	const auto y = row.area.y + 14.3f;
	const auto area = rect_t{ x - 8.0f, y - 8.0f, 16.0f, 16.0f };

	ImGui::PushID ( row.region.id );
	ImGui::PushID ( static_cast< std::int32_t > ( index ) );
	const auto region = interaction->region ( "color", area );
	ImGui::PopID ( );
	ImGui::PopID ( );

	if ( region.clicked )
	{
		popups->dropdown.close ( );
		popups->color_picker.toggle ( region.id, color, area );
	}

	popups->color_picker.track ( region.id, area );

	const auto opened = popups->color_picker.is_open ( region.id );
	const auto active = animator->approach ( region.id, e_channel::active, opened ? 1.0f : region.hover * 0.45f );
	const auto background = c_canvas::mix ( theme::group_body, IM_COL32 ( 36, 36, 36, 255 ), row.region.hover );
	const auto primary = ImGui::ColorConvertFloat4ToU32 ( color.resolve ( ImGui::GetTime ( ) ) );
	const auto secondary = color.split ? ImGui::ColorConvertFloat4ToU32 ( color.secondary ) : primary;

	canvas->palette ( x, y, c_canvas::mix ( theme::icon_palette, theme::accent, active ), background, primary, secondary );

	return region.hovered;
}

auto c_widgets::draw_selection ( std::string_view label, const selection_t& selection ) -> void
{
	auto row = this->begin_row ( label, layout::row_height );

	this->draw_label ( row, label, 19.6f );

	const auto anchor = dropdown_anchor_t{ row.area, row.area.x + 1.0f, row.area.right ( ) - 1.0f };

	if ( row.region.clicked )
	{
		popups->color_picker.close ( );
		popups->dropdown.toggle ( row.region.id, selection, anchor );
	}

	popups->dropdown.track ( row.region.id, anchor );

	const auto opened = popups->dropdown.is_open ( row.region.id );
	const auto active = animator->approach ( row.region.id, e_channel::active, opened ? 1.0f : 0.0f );
	const auto highlight = std::max ( row.region.hover, active );
	const auto color = c_canvas::mix ( theme::accent_dim, theme::accent_fill, highlight );

	this->draw_selection_text ( row, selection.describe ( ), highlight );

	canvas->chevron ( opened ? e_direction::up : e_direction::down, row.area.right ( ) - layout::inset - 4.0f, row.area.y + 13.5f, 6.6f, 1.4f, color );
}

auto c_widgets::draw_selection_text ( const row_t& row, const std::string& value, float highlight ) -> void
{
	constexpr auto speed = 34.0;
	constexpr auto pause = 1.0;

	const auto right = row.area.right ( ) - 32.5f;
	const auto left = row.label_end + 9.5f;
	const auto width = canvas->get_text_width ( text_styles::value, value );
	const auto overflow = width - ( right - left );
	const auto color = c_canvas::mix ( theme::text_value, theme::text_value_hover, highlight );

	if ( overflow <= 0.0f )
	{
		canvas->text_right ( text_styles::value, right, row.area.y + 19.6f, value, color );
		return;
	}

	auto offset = 0.0f;

	if ( row.region.hovered )
	{
		const auto travel = static_cast< double > ( overflow ) / speed;
		const auto phase = std::fmod ( static_cast< double > ( ImGui::GetCurrentContext ( )->HoveredIdTimer ), ( travel + pause ) * 2.0 );
		const auto forward = std::clamp ( phase - pause, 0.0, travel );
		const auto backward = std::clamp ( phase - travel - pause * 2.0, 0.0, travel );

		offset = static_cast< float > ( ( forward - backward ) * speed );
	}

	const auto shown = animator->approach ( row.region.id, e_channel::value, offset, 16.0f );

	canvas->push_clip ( rect_t{ left, row.area.y, right - left, row.area.height } );
	canvas->text ( text_styles::value, left - shown, row.area.y + 19.6f, value, color );
	canvas->pop_clip ( );
}

auto c_widgets::draw_edge_fades ( ) -> void
{
	constexpr auto height = 34.0f;

	const auto& view = this->column->view;
	const auto limit = std::max ( 0.0f, this->column->content - view.height );
	const auto scroll = view.y - this->content_top;
	const auto above = std::clamp ( scroll / height, 0.0f, 1.0f );
	const auto below = std::clamp ( ( limit - scroll ) / height, 0.0f, 1.0f );
	const auto solid = c_canvas::fade ( theme::window, 0.92f );
	const auto clear = c_canvas::fade ( theme::window, 0.0f );

	if ( above > 0.0f )
	{
		const auto stops = std::array< pp::GradientStop, 2 >{ pp::GradientStop{ 0.0f, c_canvas::fade ( solid, above ) }, pp::GradientStop{ 1.0f, clear } };

		canvas->gradient ( rect_t{ view.x, view.y, view.width, height }, 180.0f, stops );
	}

	if ( below > 0.0f )
	{
		const auto stops = std::array< pp::GradientStop, 2 >{ pp::GradientStop{ 0.0f, clear }, pp::GradientStop{ 1.0f, c_canvas::fade ( solid, below ) } };

		canvas->gradient ( rect_t{ view.x, view.bottom ( ) - height, view.width, height }, 180.0f, stops );
	}
}

auto c_widgets::draw_tree ( ) -> void
{
	if ( this->children.ticks.empty ( ) )
	{
		return;
	}

	const auto x = this->column->view.x + layout::inset;

	canvas->vertical_line ( x, this->children.top, this->children.ticks.back ( ) + 1.0f, theme::tree );

	for ( const auto& tick : this->children.ticks )
	{
		canvas->horizontal_line ( x + 1.0f, x + 12.0f, tick, theme::tree );
	}
}
