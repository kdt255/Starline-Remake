#include "avatar.hpp"

auto c_avatar::setup ( ID3D11Device* target_device ) -> bool
{
	this->device = target_device;

	return SUCCEEDED ( CoCreateInstance ( CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS ( &this->factory ) ) );
}

auto c_avatar::get_texture ( std::uint32_t size ) -> ImTextureRef
{
	if ( this->texture_size != size )
	{
		const auto pixels = this->decode ( size );

		if ( !pixels.empty ( ) && this->upload ( pixels, size ) )
		{
			this->texture_size = size;
		}
	}

	return ImTextureRef{ reinterpret_cast< ImTextureID > ( this->texture.Get ( ) ) };
}

auto c_avatar::shutdown ( ) -> void
{
	this->texture.Reset ( );
	this->factory.Reset ( );
	this->device.Reset ( );
	this->texture_size = 0;
}

auto c_avatar::decode ( std::uint32_t size ) -> std::vector< std::uint8_t >
{
	com_t< IWICStream > stream;
	com_t< IWICBitmapDecoder > decoder;
	com_t< IWICBitmapFrameDecode > frame;
	com_t< IWICBitmapScaler > scaler;
	com_t< IWICFormatConverter > converter;

	auto source = resources::avatar;

	if ( FAILED ( this->factory->CreateStream ( &stream ) ) || FAILED ( stream->InitializeFromMemory ( source.data ( ), static_cast< DWORD > ( source.size ( ) ) ) ) )
	{
		return { };
	}

	if ( FAILED ( this->factory->CreateDecoderFromStream ( stream.Get ( ), nullptr, WICDecodeMetadataCacheOnLoad, &decoder ) ) || FAILED ( decoder->GetFrame ( 0, &frame ) ) )
	{
		return { };
	}

	if ( FAILED ( this->factory->CreateBitmapScaler ( &scaler ) ) || FAILED ( scaler->Initialize ( frame.Get ( ), size, size, WICBitmapInterpolationModeFant ) ) )
	{
		return { };
	}

	if ( FAILED ( this->factory->CreateFormatConverter ( &converter ) ) || FAILED ( converter->Initialize ( scaler.Get ( ), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom ) ) )
	{
		return { };
	}

	const auto stride = size * 4;
	auto pixels = std::vector< std::uint8_t > ( static_cast< std::size_t > ( stride ) * size );

	if ( FAILED ( converter->CopyPixels ( nullptr, stride, static_cast< std::uint32_t > ( pixels.size ( ) ), pixels.data ( ) ) ) )
	{
		return { };
	}

	return pixels;
}

auto c_avatar::upload ( const std::vector< std::uint8_t >& pixels, std::uint32_t size ) -> bool
{
	auto description = D3D11_TEXTURE2D_DESC{ };
	description.Width = size;
	description.Height = size;
	description.MipLevels = 1;
	description.ArraySize = 1;
	description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	description.SampleDesc.Count = 1;
	description.Usage = D3D11_USAGE_IMMUTABLE;
	description.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	auto data = D3D11_SUBRESOURCE_DATA{ };
	data.pSysMem = pixels.data ( );
	data.SysMemPitch = size * 4;

	com_t< ID3D11Texture2D > resource;

	if ( FAILED ( this->device->CreateTexture2D ( &description, &data, &resource ) ) )
	{
		return false;
	}

	return SUCCEEDED ( this->device->CreateShaderResourceView ( resource.Get ( ), nullptr, this->texture.ReleaseAndGetAddressOf ( ) ) );
}
