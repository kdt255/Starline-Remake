#include "canvas.hpp"

auto c_canvas::begin_frame ( ImVec2 frame_origin, float frame_scale ) -> void
{
	this->origin = frame_origin;
	this->scale = frame_scale;
	this->opacity = 1.0f;
}

auto c_canvas::attach ( ImDrawList* target ) -> ImDrawList*
{
	const auto previous = this->draw_list;

	this->draw_list = target;

	return previous;
}

auto c_canvas::set_opacity ( float value ) -> void
{
	this->opacity = std::clamp ( value, 0.0f, 1.0f );
}

auto c_canvas::to_device ( float x, float y ) -> ImVec2
{
	return ImVec2{ this->origin.x + x * this->scale, this->origin.y + y * this->scale };
}

auto c_canvas::to_device ( const rect_t& area ) -> ImRect
{
	const auto minimum = this->to_device ( area.x, area.y );
	const auto maximum = this->to_device ( area.right ( ), area.bottom ( ) );

	return ImRect{ std::floor ( minimum.x + 0.5f ), std::floor ( minimum.y + 0.5f ), std::floor ( maximum.x + 0.5f ), std::floor ( maximum.y + 0.5f ) };
}

auto c_canvas::to_design ( ImVec2 position ) -> ImVec2
{
	return ImVec2{ ( position.x - this->origin.x ) / this->scale, ( position.y - this->origin.y ) / this->scale };
}

auto c_canvas::get_scale ( ) -> float
{
	return this->scale;
}

auto c_canvas::get_stroke ( ) -> float
{
	return std::max ( 1.0f, std::floor ( this->scale ) );
}

auto c_canvas::get_mouse ( ) -> ImVec2
{
	return this->to_design ( ImGui::GetIO ( ).MousePos );
}

auto c_canvas::push_clip ( const rect_t& area ) -> void
{
	const auto bounds = this->to_device ( area );

	ImGui::PushClipRect ( bounds.Min, bounds.Max, true );
}

auto c_canvas::pop_clip ( ) -> void
{
	ImGui::PopClipRect ( );
}

auto c_canvas::split_layers ( ) -> void
{
	this->draw_list->ChannelsSplit ( 2 );
	this->draw_list->ChannelsSetCurrent ( 1 );
}

auto c_canvas::select_layer ( std::int32_t layer ) -> void
{
	this->draw_list->ChannelsSetCurrent ( layer );
}

auto c_canvas::merge_layers ( ) -> void
{
	this->draw_list->ChannelsMerge ( );
}

auto c_canvas::fill ( const rect_t& area, ImU32 color, float rounding, std::int32_t corners ) -> void
{
	pp::FillRoundRect ( this->draw_list, this->to_device ( area ), std::round ( rounding * this->scale ), this->apply_opacity ( color ), corners );
}

auto c_canvas::stroke ( const rect_t& area, ImU32 color, float rounding, std::int32_t corners ) -> void
{
	pp::StrokeRoundRect ( this->draw_list, this->to_device ( area ), std::round ( rounding * this->scale ), this->apply_opacity ( color ), this->get_stroke ( ), pp::Stroke::Inside, corners );
}

auto c_canvas::gradient ( const rect_t& area, float angle, std::span< const pp::GradientStop > stops, float rounding, std::int32_t corners ) -> void
{
	const auto radii = pp::Radii::Uniform ( std::round ( rounding * this->scale ), corners );

	pp::FillGradient ( this->draw_list, this->to_device ( area ), radii, angle, stops.data ( ), static_cast< std::int32_t > ( stops.size ( ) ), this->opacity );
}

auto c_canvas::shadow ( const rect_t& area, float rounding, float blur, float offset, ImU32 color ) -> void
{
	auto value = pp::Shadow{ };
	value.offset = ImVec2{ 0.0f, offset * this->scale };
	value.blur = blur * this->scale;
	value.col = this->apply_opacity ( color );

	pp::BoxShadow ( this->draw_list, this->to_device ( area ), std::round ( rounding * this->scale ), value );
}

auto c_canvas::checkerboard ( const rect_t& area, float cell, ImU32 first, ImU32 second ) -> void
{
	const auto columns = static_cast< std::int32_t > ( std::ceil ( area.width / cell ) );
	const auto rows = static_cast< std::int32_t > ( std::ceil ( area.height / cell ) );

	this->fill ( area, first );

	for ( std::int32_t row = 0; row < rows; row++ )
	{
		for ( std::int32_t column = row % 2; column < columns; column += 2 )
		{
			const auto x = area.x + static_cast< float > ( column ) * cell;
			const auto y = area.y + static_cast< float > ( row ) * cell;

			this->fill ( rect_t{ x, y, std::min ( cell, area.right ( ) - x ), std::min ( cell, area.bottom ( ) - y ) }, second );
		}
	}
}

auto c_canvas::circle ( float x, float y, float radius, ImU32 color ) -> void
{
	this->draw_list->AddCircleFilled ( this->to_device ( x, y ), radius * this->scale, this->apply_opacity ( color ), 48 );
}

auto c_canvas::ring ( float x, float y, float radius, float thickness, ImU32 color ) -> void
{
	this->draw_list->PathClear ( );
	this->draw_list->PathArcTo ( this->to_device ( x, y ), radius * this->scale, 0.0f, IM_PI * 2.0f * 47.0f / 48.0f, 47 );
	this->draw_list->PathStroke ( this->apply_opacity ( color ), thickness * this->scale, ImDrawFlags_Closed );
}

auto c_canvas::horizontal_line ( float left, float right, float y, ImU32 color ) -> void
{
	const auto bounds = this->to_device ( rect_t{ left, y, right - left, 1.0f } );

	pp::HLine ( this->draw_list, bounds.Min.x, bounds.Max.x, bounds.Min.y, this->apply_opacity ( color ), this->get_stroke ( ) );
}

auto c_canvas::vertical_line ( float x, float top, float bottom, ImU32 color ) -> void
{
	const auto bounds = this->to_device ( rect_t{ x, top, 1.0f, bottom - top } );

	pp::VLine ( this->draw_list, bounds.Min.x, bounds.Min.y, bounds.Max.y, this->apply_opacity ( color ), this->get_stroke ( ) );
}

auto c_canvas::polyline ( std::span< const ImVec2 > points, ImU32 color, float thickness ) -> void
{
	this->draw_list->PathClear ( );

	for ( const auto& point : points )
	{
		this->draw_list->PathLineTo ( this->to_device ( point.x, point.y ) );
	}

	this->draw_list->PathStroke ( this->apply_opacity ( color ), thickness * this->scale );
}

auto c_canvas::text ( const text_style_t& style, float x, float baseline, std::string_view value, ImU32 color ) -> void
{
	const auto metrics = this->get_text_metrics ( style );
	const auto position = this->to_device ( x, baseline );
	const auto y = std::floor ( position.y + 0.5f ) - std::round ( metrics.baked->Ascent ) * metrics.ratio;
	const auto saved_flags = this->draw_list->Flags;

	auto pen = style.grid ? std::floor ( position.x + 0.5f ) : position.x;

	this->draw_list->Flags |= ImDrawFlags_TextNoPixelSnap;

	for ( const auto character : value )
	{
		const auto codepoint = static_cast< ImWchar > ( static_cast< std::uint8_t > ( character ) );

		metrics.font->RenderChar ( this->draw_list, metrics.size, ImVec2{ pen, y }, this->apply_opacity ( color ), codepoint );

		pen += metrics.pitch;
	}

	this->draw_list->Flags = saved_flags;
}

auto c_canvas::text_right ( const text_style_t& style, float right, float baseline, std::string_view value, ImU32 color ) -> void
{
	this->text ( style, right - this->get_text_width ( style, value ), baseline, value, color );
}

auto c_canvas::text_centered ( const text_style_t& style, float center, float baseline, std::string_view value, ImU32 color ) -> void
{
	this->text ( style, center - this->get_text_width ( style, value ) * 0.5f, baseline, value, color );
}

auto c_canvas::get_text_width ( const text_style_t& style, std::string_view value ) -> float
{
	if ( value.empty ( ) )
	{
		return 0.0f;
	}

	const auto metrics = this->get_text_metrics ( style );

	return ( metrics.pitch * static_cast< float > ( value.size ( ) - 1 ) + metrics.advance ) / this->scale;
}

auto c_canvas::icon ( e_icon value, float x, float y, float width, ImU32 color ) -> void
{
	switch ( value )
	{
		case e_icon::aimbot:
		{
			this->aimbot_icon ( x, y, width, color );
			break;
		}
		case e_icon::players:
		{
			this->font_icon ( 0xE1A4, x, y, width, color );
			break;
		}
		case e_icon::visuals:
		{
			this->font_icon ( 0xE0BA, x, y, width, color );
			break;
		}
		case e_icon::changer:
		{
			this->changer_icon ( x, y, width, color );
			break;
		}
		case e_icon::misc:
		{
			this->font_icon ( 0xE154, x, y, width, color );
			break;
		}
		case e_icon::scripts:
		{
			this->font_icon ( 0xE093, x, y, width, color );
			break;
		}
		case e_icon::search:
		{
			this->font_icon ( 0xE151, x, y, width, color );
			break;
		}
		case e_icon::save:
		{
			this->font_icon ( 0xE14D, x, y, width, color );
			break;
		}
		case e_icon::layers:
		{
			this->layers_icon ( x, y, width, color );
			break;
		}
		case e_icon::branch:
		{
			this->font_icon ( 0xE0E2, x, y, width, color );
			break;
		}
		case e_icon::plus:
		{
			this->font_icon ( 0xE13D, x, y, width, color );
			break;
		}
		case e_icon::reset:
		{
			this->font_icon ( 0xE148, x, y, width, color );
			break;
		}
	}
}

auto c_canvas::chevron ( e_direction direction, float x, float y, float size, float thickness, ImU32 color ) -> void
{
	const auto half = size * 0.5f;
	const auto depth = size * 0.25f;

	auto points = std::array< ImVec2, 3 >{ ImVec2{ x - half, y - depth }, ImVec2{ x, y + depth }, ImVec2{ x + half, y - depth } };

	if ( direction == e_direction::up )
	{
		points = { ImVec2{ x - half, y + depth }, ImVec2{ x, y - depth }, ImVec2{ x + half, y + depth } };
	}
	else if ( direction == e_direction::right )
	{
		points = { ImVec2{ x - depth, y - half }, ImVec2{ x + depth, y }, ImVec2{ x - depth, y + half } };
	}

	this->polyline ( points, color, thickness );
}

auto c_canvas::check_mark ( float x, float y, ImU32 color ) -> void
{
	const auto points = std::array< ImVec2, 3 >{ ImVec2{ x - 4.1f, y + 0.2f }, ImVec2{ x - 1.1f, y + 3.0f }, ImVec2{ x + 4.3f, y - 2.6f } };

	this->polyline ( points, color, 1.7f );
}

auto c_canvas::palette ( float x, float y, ImU32 color, ImU32 background, ImU32 primary, ImU32 secondary ) -> void
{
	constexpr auto holes = std::array< ImVec2, 4 >{ ImVec2{ -4.6f, 0.9f }, ImVec2{ -3.6f, -2.7f }, ImVec2{ 0.0f, -4.6f }, ImVec2{ 3.5f, -2.7f } };

	this->circle ( x, y, 7.1f, color );

	for ( const auto& hole : holes )
	{
		this->circle ( x + hole.x, y + hole.y, 0.95f, background );
	}

	this->circle ( x + 3.9f, y + 4.1f, 4.3f, background );

	if ( primary == secondary )
	{
		this->circle ( x + 3.9f, y + 4.1f, 3.2f, primary );
		return;
	}

	const auto stops = std::array< pp::GradientStop, 2 >{ pp::GradientStop{ 0.0f, primary }, pp::GradientStop{ 1.0f, secondary } };

	this->gradient ( rect_t{ x + 0.7f, y + 0.9f, 6.4f, 6.4f }, 90.0f, stops, 3.2f );
}

auto c_canvas::profile_picture ( float x, float y, float radius ) -> void
{
	const auto bounds = this->to_device ( rect_t{ x - radius, y - radius, radius * 2.0f, radius * 2.0f } );
	const auto texture = avatar->get_texture ( static_cast< std::uint32_t > ( bounds.GetWidth ( ) ) );

	this->draw_list->AddImageRounded ( texture, bounds.Min, bounds.Max, ImVec2{ 0.0f, 0.0f }, ImVec2{ 1.0f, 1.0f }, this->apply_opacity ( IM_COL32_WHITE ), bounds.GetWidth ( ) * 0.5f );
	this->ring ( x, y, radius - 0.5f, 1.0f, c_canvas::fade ( theme::accent, 0.55f ) );
}

auto c_canvas::mix ( ImU32 from, ImU32 to, float amount ) -> ImU32
{
	const auto first = ImGui::ColorConvertU32ToFloat4 ( from );
	const auto second = ImGui::ColorConvertU32ToFloat4 ( to );

	return ImGui::ColorConvertFloat4ToU32 ( ImLerp ( first, second, std::clamp ( amount, 0.0f, 1.0f ) ) );
}

auto c_canvas::fade ( ImU32 color, float amount ) -> ImU32
{
	return pp::WithAlpha ( color, amount );
}

auto c_canvas::apply_opacity ( ImU32 color ) -> ImU32
{
	return pp::WithAlpha ( color, this->opacity );
}

auto c_canvas::get_text_metrics ( const text_style_t& style ) -> text_metrics_t
{
	constexpr auto x_height_ratio = 0.532f;
	constexpr auto advance_ratio = 0.6f;

	const auto requested = style.size * this->scale;
	const auto snapped = std::round ( requested * x_height_ratio ) / x_height_ratio;
	const auto pitch = ( style.size * advance_ratio + style.tracking ) * this->scale;

	auto result = text_metrics_t{ };
	result.size = fonts->get_pixel_size ( style.grid ? snapped : requested );
	result.font = fonts->get_native ( style.font, result.size );
	result.baked = result.font->GetFontBaked ( result.size );
	result.ratio = result.size / result.baked->Size;
	result.advance = result.baked->GetCharAdvance ( 'x' ) * result.ratio;
	result.pitch = style.grid ? std::round ( pitch ) : pitch;

	return result;
}

auto c_canvas::font_icon ( ImWchar glyph, float x, float y, float width, ImU32 color ) -> void
{
	constexpr auto reference_size = 32.0f;

	const auto font = fonts->get_native ( e_font::icons, reference_size );
	const auto reference = font->GetFontBaked ( reference_size )->FindGlyph ( glyph );
	if ( !reference )
	{
		return;
	}

	const auto size = reference_size * width * this->scale / ( reference->X1 - reference->X0 );
	const auto baked = fonts->get_native ( e_font::icons, size )->GetFontBaked ( size );
	const auto shape = baked->FindGlyph ( glyph );
	const auto ratio = size / baked->Size;
	const auto center = this->to_device ( x, y );
	const auto position = ImVec2{ center.x - ( shape->X0 + shape->X1 ) * 0.5f * ratio, center.y - ( shape->Y0 + shape->Y1 ) * 0.5f * ratio };
	const auto saved_flags = this->draw_list->Flags;

	this->draw_list->Flags |= ImDrawFlags_TextNoPixelSnap;
	font->RenderChar ( this->draw_list, size, position, this->apply_opacity ( color ), glyph );
	this->draw_list->Flags = saved_flags;
}

auto c_canvas::aimbot_icon ( float x, float y, float width, ImU32 color ) -> void
{
	constexpr auto thickness = 1.3f;

	const auto radius = width * 0.5f - thickness * 0.5f;
	const auto inner = radius * 0.4f;

	this->ring ( x, y, radius, thickness, color );
	this->ring ( x, y, inner, thickness, color );

	for ( const auto& direction : std::array< ImVec2, 4 >{ ImVec2{ 1.0f, 0.0f }, ImVec2{ 0.0f, 1.0f }, ImVec2{ -1.0f, 0.0f }, ImVec2{ 0.0f, -1.0f } } )
	{
		const auto points = std::array< ImVec2, 2 >{ ImVec2{ x + direction.x * radius, y + direction.y * radius }, ImVec2{ x + direction.x * radius * 0.62f, y + direction.y * radius * 0.62f } };

		this->polyline ( points, color, thickness );
	}
}

auto c_canvas::changer_icon ( float x, float y, float width, ImU32 color ) -> void
{
	const auto unit = width / 20.0f;

	const auto place = [ this, x, y, unit ] ( float local_x, float local_y ) -> ImVec2
	{
		return this->to_device ( x + ( local_x - 12.0f ) * unit, y + ( local_y - 11.5f ) * unit );
	};

	this->draw_list->PathClear ( );
	this->draw_list->PathArcTo ( place ( 12.0f, 6.0f ), 2.0f * unit * this->scale, 0.0f, -IM_PI, 16 );
	this->draw_list->PathBezierCubicCurveTo ( place ( 10.0f, 7.667f ), place ( 10.67f, 9.0f ), place ( 12.0f, 10.0f ), 10 );
	this->draw_list->PathLineTo ( place ( 19.96f, 14.43f ) );
	this->draw_list->PathBezierCubicCurveTo ( place ( 20.6f, 14.78f ), place ( 21.0f, 15.45f ), place ( 21.0f, 16.18f ), 8 );
	this->draw_list->PathLineTo ( place ( 21.0f, 17.0f ) );
	this->draw_list->PathBezierCubicCurveTo ( place ( 21.0f, 18.1f ), place ( 20.1f, 19.0f ), place ( 19.0f, 19.0f ), 8 );
	this->draw_list->PathLineTo ( place ( 5.0f, 19.0f ) );
	this->draw_list->PathBezierCubicCurveTo ( place ( 3.9f, 19.0f ), place ( 3.0f, 18.1f ), place ( 3.0f, 17.0f ), 8 );
	this->draw_list->PathLineTo ( place ( 3.0f, 16.18f ) );
	this->draw_list->PathBezierCubicCurveTo ( place ( 3.0f, 15.45f ), place ( 3.4f, 14.78f ), place ( 4.04f, 14.43f ), 8 );
	this->draw_list->PathLineTo ( place ( 12.0f, 10.0f ) );
	this->draw_list->PathStroke ( this->apply_opacity ( color ), 1.3f * this->scale );
}

auto c_canvas::layers_icon ( float x, float y, float width, ImU32 color ) -> void
{
	const auto half = width * 0.5f;
	const auto rise = half * 0.5f;
	const auto top = y - half * 0.42f;

	const auto diamond = std::array< ImVec2, 4 >{ this->to_device ( x, top - rise ), this->to_device ( x + half, top ), this->to_device ( x, top + rise ), this->to_device ( x - half, top ) };

	this->draw_list->AddConvexPolyFilled ( diamond.data ( ), static_cast< std::int32_t > ( diamond.size ( ) ), this->apply_opacity ( color ) );

	for ( const auto& offset : std::array< float, 2 >{ 2.2f, 4.5f } )
	{
		const auto points = std::array< ImVec2, 3 >{ ImVec2{ x - half + 0.4f, top + offset }, ImVec2{ x, top + offset + rise }, ImVec2{ x + half - 0.4f, top + offset } };

		this->polyline ( points, color, 1.3f );
	}
}
