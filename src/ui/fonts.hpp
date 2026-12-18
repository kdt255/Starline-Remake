#pragma once

#include <external/includes.hpp>

enum class e_font
{
	regular,
	medium,
	label,
	semibold,
	icons
};

struct text_style_t
{
	e_font font{ };
	float size{ 14.0f };
	float tracking{ };
	bool grid{ true };
};

namespace text_styles
{
	constexpr text_style_t body{ e_font::label, 14.0f, 0.0f, false };
	constexpr text_style_t value{ e_font::medium, 13.0f, -0.1f };
	constexpr text_style_t number{ e_font::medium, 13.0f, -0.1f };
	constexpr text_style_t brand{ e_font::medium, 13.0f, 2.1f };
	constexpr text_style_t nav{ e_font::medium, 13.0f, 0.0f };
	constexpr text_style_t nav_active{ e_font::semibold, 13.0f, 0.0f };
	constexpr text_style_t tab{ e_font::medium, 13.0f, 0.2f };
	constexpr text_style_t tab_active{ e_font::semibold, 13.0f, 0.0f };
	constexpr text_style_t title{ e_font::medium, 11.3f, 1.2f };
	constexpr text_style_t footer{ e_font::medium, 13.0f, 0.75f };
	constexpr text_style_t footer_active{ e_font::semibold, 13.0f, 0.75f };
	constexpr text_style_t option_active{ e_font::semibold, 13.0f, -0.1f };
	constexpr text_style_t hint{ e_font::semibold, 11.3f, 0.0f };
	constexpr text_style_t hint_large{ e_font::semibold, 13.0f, 0.0f };
	constexpr text_style_t chip{ e_font::medium, 11.3f, 0.2f };
	constexpr text_style_t input{ e_font::medium, 13.0f, 0.0f };
}

class c_fonts
{
private:
	std::array< ImFont*, 5 > loaded{ };

public:
	auto setup ( const std::filesystem::path& directory ) -> bool;
	auto get ( e_font font ) -> ImFont*;
	auto get_native ( e_font font, float pixel_size ) -> ImFont*;
	auto get_pixel_size ( float size ) -> float;
};

inline auto fonts = std::make_shared< c_fonts > ( );
