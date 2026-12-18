#pragma once

#include <external/includes.hpp>

class c_renderer
{
private:
	template< typename t >
	using com_t = Microsoft::WRL::ComPtr< t >;

	com_t< ID3D11Device > device{ };
	com_t< ID3D11DeviceContext > context{ };
	com_t< IDXGISwapChain1 > swap_chain{ };
	com_t< ID3D11RenderTargetView > target{ };
	com_t< IDCompositionDevice > composition{ };
	com_t< IDCompositionTarget > composition_target{ };
	com_t< IDCompositionVisual > visual{ };

public:
	auto setup ( HWND window, std::uint32_t width, std::uint32_t height ) -> bool;
	auto resize ( std::uint32_t width, std::uint32_t height ) -> bool;
	auto present ( ImDrawData* data ) -> bool;
	auto shutdown ( ) -> void;
	auto get_device ( ) -> ID3D11Device*;
	auto get_context ( ) -> ID3D11DeviceContext*;

private:
	auto create_device ( ) -> bool;
	auto create_swap_chain ( std::uint32_t width, std::uint32_t height ) -> bool;
	auto create_composition ( HWND window ) -> bool;
	auto create_target ( ) -> bool;
};

inline auto renderer = std::make_shared< c_renderer > ( );
