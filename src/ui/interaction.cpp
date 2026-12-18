#include "interaction.hpp"

auto c_interaction::region ( std::string_view name, const rect_t& area, bool press_on_click ) -> region_t
{
	auto result = region_t{ };
	result.id = ImGui::GetCurrentWindow ( )->GetID ( name.data ( ), name.data ( ) + name.size ( ) );

	const auto bounds = canvas->to_device ( area );

	if ( !ImGui::ItemAdd ( bounds, result.id ) )
	{
		result.hover = animator->approach ( result.id, e_channel::hover, 0.0f );
		return result;
	}

	const auto flags = press_on_click ? ImGuiButtonFlags_PressedOnClick : ImGuiButtonFlags_None;

	result.clicked = ImGui::ButtonBehavior ( bounds, result.id, &result.hovered, &result.held, flags );
	result.right_clicked = result.hovered && ImGui::IsMouseClicked ( ImGuiMouseButton_Right );
	result.hover = animator->approach ( result.id, e_channel::hover, result.hovered || result.held ? 1.0f : 0.0f );

	return result;
}

auto c_interaction::is_hovering ( const rect_t& area ) -> bool
{
	const auto bounds = canvas->to_device ( area );

	return ImGui::IsWindowHovered ( ImGuiHoveredFlags_AllowWhenBlockedByActiveItem ) && ImGui::IsMouseHoveringRect ( bounds.Min, bounds.Max );
}
