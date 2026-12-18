#include "renderer.hpp"

auto c_renderer::setup ( HWND window, std::uint32_t width, std::uint32_t height ) -> bool
{
	return this->create_device ( ) && this->create_swap_chain ( width, height ) && this->create_composition ( window ) && this->create_target ( );
}

auto c_renderer::resize ( std::uint32_t width, std::uint32_t height ) -> bool
{
	this->context->OMSetRenderTargets ( 0, nullptr, nullptr );
	this->target.Reset ( );

	if ( FAILED ( this->swap_chain->ResizeBuffers ( 0, width, height, DXGI_FORMAT_UNKNOWN, 0 ) ) )
	{
		return false;
	}

	return this->create_target ( );
}

auto c_renderer::present ( ImDrawData* data ) -> bool
{
	constexpr float clear_color[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

	this->context->OMSetRenderTargets ( 1, this->target.GetAddressOf ( ), nullptr );
	this->context->ClearRenderTargetView ( this->target.Get ( ), clear_color );

	ImGui_ImplDX11_RenderDrawData ( data );

	const auto result = this->swap_chain->Present ( 1, 0 );

	return result != DXGI_ERROR_DEVICE_REMOVED && result != DXGI_ERROR_DEVICE_RESET;
}

auto c_renderer::shutdown ( ) -> void
{
	if ( this->context )
	{
		this->context->ClearState ( );
	}

	this->visual.Reset ( );
	this->composition_target.Reset ( );
	this->composition.Reset ( );
	this->target.Reset ( );
	this->swap_chain.Reset ( );
	this->context.Reset ( );
	this->device.Reset ( );
}

auto c_renderer::get_device ( ) -> ID3D11Device*
{
	return this->device.Get ( );
}

auto c_renderer::get_context ( ) -> ID3D11DeviceContext*
{
	return this->context.Get ( );
}

auto c_renderer::create_device ( ) -> bool
{
	for ( const auto driver : { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP } )
	{
		const auto result = D3D11CreateDevice ( nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, this->device.ReleaseAndGetAddressOf ( ), nullptr, this->context.ReleaseAndGetAddressOf ( ) );
		if ( SUCCEEDED ( result ) )
		{
			return true;
		}
	}

	return false;
}

auto c_renderer::create_swap_chain ( std::uint32_t width, std::uint32_t height ) -> bool
{
	com_t< IDXGIDevice > dxgi_device;
	com_t< IDXGIAdapter > adapter;
	com_t< IDXGIFactory2 > factory;

	if ( FAILED ( this->device.As ( &dxgi_device ) ) || FAILED ( dxgi_device->GetAdapter ( &adapter ) ) || FAILED ( adapter->GetParent ( IID_PPV_ARGS ( &factory ) ) ) )
	{
		return false;
	}

	auto description = DXGI_SWAP_CHAIN_DESC1{ };
	description.Width = width;
	description.Height = height;
	description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	description.SampleDesc.Count = 1;
	description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	description.BufferCount = 2;
	description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
	description.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;

	return SUCCEEDED ( factory->CreateSwapChainForComposition ( this->device.Get ( ), &description, nullptr, &this->swap_chain ) );
}

auto c_renderer::create_composition ( HWND window ) -> bool
{
	com_t< IDXGIDevice > dxgi_device;

	if ( FAILED ( this->device.As ( &dxgi_device ) ) || FAILED ( DCompositionCreateDevice ( dxgi_device.Get ( ), IID_PPV_ARGS ( &this->composition ) ) ) )
	{
		return false;
	}

	if ( FAILED ( this->composition->CreateTargetForHwnd ( window, TRUE, &this->composition_target ) ) || FAILED ( this->composition->CreateVisual ( &this->visual ) ) )
	{
		return false;
	}

	return SUCCEEDED ( this->visual->SetContent ( this->swap_chain.Get ( ) ) ) && SUCCEEDED ( this->composition_target->SetRoot ( this->visual.Get ( ) ) ) && SUCCEEDED ( this->composition->Commit ( ) );
}

auto c_renderer::create_target ( ) -> bool
{
	com_t< ID3D11Texture2D > back_buffer;

	if ( FAILED ( this->swap_chain->GetBuffer ( 0, IID_PPV_ARGS ( &back_buffer ) ) ) )
	{
		return false;
	}

	return SUCCEEDED ( this->device->CreateRenderTargetView ( back_buffer.Get ( ), nullptr, &this->target ) );
}
