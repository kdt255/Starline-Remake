#include "application.hpp"

auto c_application::setup ( HINSTANCE instance ) -> bool
{
	if ( !window->setup ( instance, layout::window_width, layout::window_height ) )
	{
		return false;
	}

	const auto size = window->get_size ( );

	if ( !renderer->setup ( window->get_handle ( ), static_cast< std::uint32_t > ( size.cx ), static_cast< std::uint32_t > ( size.cy ) ) )
	{
		return false;
	}

	if ( !this->setup_interface ( ) )
	{
		return false;
	}

	window->show ( );

	return true;
}

auto c_application::run ( ) -> bool
{
	while ( window->poll ( ) )
	{
		if ( window->is_minimized ( ) )
		{
			Sleep ( 16 );
			continue;
		}

		if ( window->take_resize ( ) )
		{
			const auto size = window->get_size ( );

			if ( !renderer->resize ( static_cast< std::uint32_t > ( size.cx ), static_cast< std::uint32_t > ( size.cy ) ) )
			{
				return false;
			}
		}

		if ( !this->draw_frame ( ) )
		{
			return false;
		}
	}

	return true;
}

auto c_application::shutdown ( ) -> void
{
	if ( ImGui::GetCurrentContext ( ) )
	{
		if ( ImGui::GetIO ( ).BackendRendererUserData )
		{
			ImGui_ImplDX11_Shutdown ( );
		}

		if ( ImGui::GetIO ( ).BackendPlatformUserData )
		{
			ImGui_ImplWin32_Shutdown ( );
		}

		ImGui::DestroyContext ( );
	}

	avatar->shutdown ( );

	renderer->shutdown ( );

	window->shutdown ( );
}

auto c_application::setup_interface ( ) -> bool
{
	ImGui::CreateContext ( );
	ImGui::GetIO ( ).IniFilename = nullptr;

	if ( !ImGui_ImplWin32_Init ( window->get_handle ( ) ) || !ImGui_ImplDX11_Init ( renderer->get_device ( ), renderer->get_context ( ) ) )
	{
		return false;
	}

	return avatar->setup ( renderer->get_device ( ) ) && fonts->setup ( this->get_font_directory ( ) );
}

auto c_application::draw_frame ( ) -> bool
{
	ImGui_ImplDX11_NewFrame ( );
	ImGui_ImplWin32_NewFrame ( );
	ImGui::NewFrame ( );

	menu->render ( window->get_scale ( ) );

	ImGui::Render ( );

	if ( !renderer->present ( ImGui::GetDrawData ( ) ) )
	{
		return false;
	}

	if ( menu->take_drag_request ( ) )
	{
		window->begin_drag ( );
	}

	return true;
}

auto c_application::get_font_directory ( ) -> std::filesystem::path
{
	std::array< wchar_t, 32768 > path{ };

	GetModuleFileNameW ( nullptr, path.data ( ), static_cast< DWORD > ( path.size ( ) ) );

	return std::filesystem::path{ path.data ( ) }.parent_path ( ) / "fonts";
}
