#pragma once

#include <external/includes.hpp>

enum class e_channel : std::uint32_t
{
	hover = 1,
	active,
	expand,
	value,
	scroll,
	fade
};

class c_animator
{
private:
	std::unordered_map< std::uint64_t, float > values{ };

public:
	auto approach ( ImGuiID id, e_channel channel, float target, float rate = 22.0f ) -> float;
	auto set ( ImGuiID id, e_channel channel, float value ) -> void;

private:
	auto get_key ( ImGuiID id, e_channel channel ) -> std::uint64_t;
};

inline auto animator = std::make_shared< c_animator > ( );
