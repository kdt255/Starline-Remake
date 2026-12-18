#pragma once

#include <src/ui/popups.hpp>

struct row_options_t
{
	bool* expanded{ };
	std::span< color_setting_t > colors{ };
	std::string_view hint{ };
};

struct row_t
{
	rect_t area{ };
	region_t region{ };
	float label_end{ };
};

struct column_t
{
	rect_t view{ };
	ImGuiID id{ };
	float target{ };
	float content{ };
};

struct children_t
{
	ImGuiID id{ };
	float top{ };
	float progress{ };
	std::vector< float > ticks{ };
};

class c_widgets
{
private:
	std::unordered_map< ImGuiID, column_t > columns{ };
	std::unordered_map< ImGuiID, float > children_heights{ };
	children_t children{ };
	column_t* column{ };
	float cursor{ };
	float content_top{ };
	float group_top{ };
	float indent{ };

public:
	auto begin_column ( std::string_view name, const rect_t& view ) -> void;
	auto end_column ( ) -> void;
	auto begin_group ( std::string_view title ) -> void;
	auto end_group ( ) -> void;
	auto begin_children ( std::string_view name, bool expanded ) -> bool;
	auto end_children ( ) -> void;

public:
	auto toggle ( std::string_view label, bool& value, const row_options_t& options = { } ) -> bool;
	auto slider ( std::string_view label, float& value, float minimum, float maximum, const char* format ) -> bool;
	auto combo ( std::string_view label, std::int32_t& value, std::span< const std::string_view > options ) -> void;
	auto multi_combo ( std::string_view label, std::span< bool > values, std::span< const std::string_view > options ) -> void;

private:
	auto begin_row ( std::string_view label, float height ) -> row_t;
	auto draw_label ( row_t& row, std::string_view label, float baseline ) -> void;
	auto draw_expander ( const row_t& row, bool expanded ) -> void;
	auto draw_check_box ( const row_t& row, bool value ) -> void;
	auto draw_color_button ( const row_t& row, color_setting_t& color, std::size_t index ) -> bool;
	auto draw_selection ( std::string_view label, const selection_t& selection ) -> void;
	auto draw_selection_text ( const row_t& row, const std::string& value, float highlight ) -> void;
	auto draw_edge_fades ( ) -> void;
	auto draw_tree ( ) -> void;
};

inline auto widgets = std::make_shared< c_widgets > ( );
