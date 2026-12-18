#pragma once

#include <external/includes.hpp>

namespace theme
{
	constexpr ImU32 window{ IM_COL32 ( 32, 32, 31, 255 ) };
	constexpr ImU32 header{ IM_COL32 ( 34, 34, 33, 255 ) };
	constexpr ImU32 sub_bar{ IM_COL32 ( 27, 27, 26, 255 ) };
	constexpr ImU32 footer{ IM_COL32 ( 23, 25, 24, 255 ) };
	constexpr ImU32 group_header{ IM_COL32 ( 27, 27, 27, 255 ) };
	constexpr ImU32 group_body{ IM_COL32 ( 31, 31, 31, 255 ) };
	constexpr ImU32 popup{ IM_COL32 ( 26, 27, 26, 255 ) };
	constexpr ImU32 field{ IM_COL32 ( 23, 23, 23, 255 ) };
	constexpr ImU32 border{ IM_COL32 ( 39, 39, 38, 255 ) };
	constexpr ImU32 window_border{ IM_COL32 ( 58, 58, 60, 255 ) };
	constexpr ImU32 popup_border{ IM_COL32 ( 84, 103, 95, 255 ) };
	constexpr ImU32 tree{ IM_COL32 ( 50, 49, 58, 255 ) };
	constexpr ImU32 row_hover{ IM_COL32 ( 255, 255, 255, 5 ) };
	constexpr ImU32 track{ IM_COL32 ( 49, 49, 49, 255 ) };

	constexpr ImU32 accent{ IM_COL32 ( 166, 247, 207, 255 ) };
	constexpr ImU32 accent_fill{ IM_COL32 ( 111, 162, 137, 255 ) };
	constexpr ImU32 accent_dim{ IM_COL32 ( 71, 88, 81, 255 ) };
	constexpr ImU32 accent_chevron{ IM_COL32 ( 122, 176, 151, 255 ) };
	constexpr ImU32 check_top{ IM_COL32 ( 160, 242, 201, 255 ) };
	constexpr ImU32 check_bottom{ IM_COL32 ( 101, 152, 130, 255 ) };
	constexpr ImU32 check_mark{ IM_COL32 ( 24, 50, 39, 255 ) };
	constexpr ImU32 box_top{ IM_COL32 ( 31, 31, 31, 255 ) };
	constexpr ImU32 box_bottom{ IM_COL32 ( 22, 22, 22, 255 ) };
	constexpr ImU32 box_border{ IM_COL32 ( 38, 38, 38, 255 ) };

	constexpr ImU32 text{ IM_COL32 ( 216, 219, 220, 255 ) };
	constexpr ImU32 text_value{ IM_COL32 ( 110, 110, 110, 255 ) };
	constexpr ImU32 text_value_hover{ IM_COL32 ( 164, 164, 164, 255 ) };
	constexpr ImU32 text_nav{ IM_COL32 ( 116, 116, 114, 255 ) };
	constexpr ImU32 text_tab{ IM_COL32 ( 96, 96, 95, 255 ) };
	constexpr ImU32 text_title{ IM_COL32 ( 88, 88, 88, 255 ) };
	constexpr ImU32 text_footer{ IM_COL32 ( 70, 70, 70, 255 ) };
	constexpr ImU32 text_option{ IM_COL32 ( 96, 96, 96, 255 ) };
	constexpr ImU32 text_disabled{ IM_COL32 ( 46, 46, 46, 255 ) };
	constexpr ImU32 icon_nav{ IM_COL32 ( 98, 98, 96, 255 ) };
	constexpr ImU32 icon_tool{ IM_COL32 ( 68, 68, 66, 255 ) };
	constexpr ImU32 icon_chevron{ IM_COL32 ( 78, 78, 78, 255 ) };
	constexpr ImU32 icon_palette{ IM_COL32 ( 124, 123, 130, 255 ) };
}

namespace layout
{
	constexpr float window_width{ 800.0f };
	constexpr float window_height{ 566.0f };
	constexpr float window_rounding{ 6.0f };
	constexpr float header_height{ 69.0f };
	constexpr float sub_bar_height{ 35.0f };
	constexpr float footer_top{ 527.0f };
	constexpr float column_left{ 8.0f };
	constexpr float column_right{ 404.0f };
	constexpr float column_width{ 388.0f };
	constexpr float column_padding{ 6.0f };
	constexpr float group_gap{ 4.0f };
	constexpr float group_header{ 30.0f };
	constexpr float group_rounding{ 3.0f };
	constexpr float inset{ 12.0f };
	constexpr float row_height{ 29.0f };
	constexpr float slider_height{ 39.0f };
	constexpr float child_indent{ 23.0f };
	constexpr float child_padding{ 4.0f };
	constexpr float check_size{ 17.0f };
	constexpr float option_height{ 24.5f };
}
