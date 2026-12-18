#pragma once

#include <src/resources/avatar_data.hpp>

class c_avatar
{
private:
	template< typename t >
	using com_t = Microsoft::WRL::ComPtr< t >;

	com_t< ID3D11Device > device{ };
	com_t< ID3D11ShaderResourceView > texture{ };
	com_t< IWICImagingFactory > factory{ };
	std::uint32_t texture_size{ };

public:
	auto setup ( ID3D11Device* target_device ) -> bool;
	auto get_texture ( std::uint32_t size ) -> ImTextureRef;
	auto shutdown ( ) -> void;

private:
	auto decode ( std::uint32_t size ) -> std::vector< std::uint8_t >;
	auto upload ( const std::vector< std::uint8_t >& pixels, std::uint32_t size ) -> bool;
};

inline auto avatar = std::make_shared< c_avatar > ( );
