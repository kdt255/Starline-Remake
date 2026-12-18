#include "window.hpp"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler ( HWND window, UINT message, WPARAM first, LPARAM second );

auto c_window::setup ( HINSTANCE instance, float width, float height ) -> bool
{
	constexpr auto class_name = L"starline_window";

	ImGui_ImplWin32_EnableDpiAwareness ( );

	this->design_width = width;
	this->design_height = height;
	this->scale = ImGui_ImplWin32_GetDpiScaleForMonitor ( MonitorFromPoint ( POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY ) );

	auto description = WNDCLASSEXW{ };
	description.cbSize = sizeof ( description );
	description.lpfnWndProc = c_window::procedure;
	description.hInstance = instance;
	description.hCursor = LoadCursorW ( nullptr, IDC_ARROW );
	description.lpszClassName = class_name;

	if ( !RegisterClassExW ( &description ) )
	{
		return false;
	}

	const auto size = this->get_size ( );
	const auto x = ( GetSystemMetrics ( SM_CXSCREEN ) - size.cx ) / 2;
	const auto y = ( GetSystemMetrics ( SM_CYSCREEN ) - size.cy ) / 2;

	this->handle = CreateWindowExW ( WS_EX_NOREDIRECTIONBITMAP | WS_EX_APPWINDOW, class_name, L"Starline-Remake", WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX, x, y, size.cx, size.cy, nullptr, nullptr, instance, this );

	return this->handle != nullptr;
}

auto c_window::poll ( ) -> bool
{
	auto message = MSG{ };

	while ( PeekMessageW ( &message, nullptr, 0, 0, PM_REMOVE ) )
	{
		TranslateMessage ( &message );
		DispatchMessageW ( &message );
	}

	return !this->closed;
}

auto c_window::show ( ) -> void
{
	ShowWindow ( this->handle, SW_SHOW );
	SetForegroundWindow ( this->handle );
}

auto c_window::begin_drag ( ) -> void
{
	ReleaseCapture ( );

	SendMessageW ( this->handle, WM_NCLBUTTONDOWN, HTCAPTION, 0 );

	ImGui::GetIO ( ).AddMouseButtonEvent ( ImGuiMouseButton_Left, false );
}

auto c_window::shutdown ( ) -> void
{
	if ( this->handle )
	{
		DestroyWindow ( this->handle );
		this->handle = nullptr;
	}
}

auto c_window::take_resize ( ) -> bool
{
	return std::exchange ( this->resized, false );
}

auto c_window::is_minimized ( ) -> bool
{
	return IsIconic ( this->handle ) != FALSE;
}

auto c_window::get_handle ( ) -> HWND
{
	return this->handle;
}

auto c_window::get_scale ( ) -> float
{
	return this->scale;
}

auto c_window::get_size ( ) -> SIZE
{
	return SIZE{ static_cast< LONG > ( std::lround ( this->design_width * this->scale ) ), static_cast< LONG > ( std::lround ( this->design_height * this->scale ) ) };
}

auto c_window::handle_message ( UINT message, WPARAM first, LPARAM second ) -> LRESULT
{
	switch ( message )
	{
		case WM_DPICHANGED:
		{
			const auto suggested = reinterpret_cast< const RECT* > ( second );

			this->scale = static_cast< float > ( HIWORD ( first ) ) / 96.0f;
			this->resized = true;

			const auto size = this->get_size ( );

			SetWindowPos ( this->handle, nullptr, suggested->left, suggested->top, size.cx, size.cy, SWP_NOZORDER | SWP_NOACTIVATE );
			return 0;
		}
		case WM_SYSCOMMAND:
		{
			if ( ( first & 0xFFF0 ) == SC_KEYMENU )
			{
				return 0;
			}

			break;
		}
		case WM_CLOSE:
		{
			this->closed = true;
			return 0;
		}
		default:
		{
			break;
		}
	}

	return DefWindowProcW ( this->handle, message, first, second );
}

auto CALLBACK c_window::procedure ( HWND handle, UINT message, WPARAM first, LPARAM second ) -> LRESULT
{
	if ( message == WM_NCCREATE )
	{
		const auto creation = reinterpret_cast< const CREATESTRUCTW* > ( second );
		const auto created = static_cast< c_window* > ( creation->lpCreateParams );

		created->handle = handle;
		SetWindowLongPtrW ( handle, GWLP_USERDATA, reinterpret_cast< LONG_PTR > ( created ) );
	}

	if ( ImGui_ImplWin32_WndProcHandler ( handle, message, first, second ) )
	{
		return 1;
	}

	const auto owner = reinterpret_cast< c_window* > ( GetWindowLongPtrW ( handle, GWLP_USERDATA ) );
	if ( !owner )
	{
		return DefWindowProcW ( handle, message, first, second );
	}

	return owner->handle_message ( message, first, second );
}
