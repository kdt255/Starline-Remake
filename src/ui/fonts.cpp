#include "fonts.hpp"

auto c_fonts::setup ( const std::filesystem::path& directory ) -> bool
{
	constexpr auto files = std::array< std::string_view, 5 >{ "geist_mono_400.ttf", "geist_mono_500.ttf", "geist_mono_550.ttf", "geist_mono_600.ttf", "lucide.ttf" };

	auto config = ImFontConfig{ };
	config.OversampleH = 2;
	config.OversampleV = 2;
	config.PixelSnapH = false;

	for ( std::size_t index = 0; index < files.size ( ); index++ )
	{
		const auto path = directory / files[ index ];
		if ( !std::filesystem::exists ( path ) )
		{
			return false;
		}

		const auto encoded = path.u8string ( );

		this->loaded[ index ] = ImGui::GetIO ( ).Fonts->AddFontFromFileTTF ( reinterpret_cast< const char* > ( encoded.c_str ( ) ), this->get_pixel_size ( 14.0f ), &config );

		if ( !this->loaded[ index ] )
		{
			return false;
		}
	}

	return true;
}

auto c_fonts::get ( e_font font ) -> ImFont*
{
	return this->loaded[ static_cast< std::size_t > ( font ) ];
}

auto c_fonts::get_native ( e_font font, float pixel_size ) -> ImFont*
{
	const auto result = this->get ( font );

	result->CurrentRasterizerDensity = pixel_size / ImGui::GetRoundedFontSize ( pixel_size );

	return result;
}

auto c_fonts::get_pixel_size ( float size ) -> float
{
	constexpr auto line_height_ratio = 1.3f;

	return size * line_height_ratio;
}
