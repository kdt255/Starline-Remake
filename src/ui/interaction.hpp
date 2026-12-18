#pragma once

#include <src/ui/canvas.hpp>
#include <src/ui/animator.hpp>

struct region_t
{
	ImGuiID id{ };
	bool hovered{ };
	bool held{ };
	bool clicked{ };
	bool right_clicked{ };
	float hover{ };
};

class c_interaction
{
public:
	auto region ( std::string_view name, const rect_t& area, bool press_on_click = false ) -> region_t;
	auto is_hovering ( const rect_t& area ) -> bool;
};

inline auto interaction = std::make_shared< c_interaction > ( );
