#include "animator.hpp"

auto c_animator::approach ( ImGuiID id, e_channel channel, float target, float rate ) -> float
{
	constexpr auto settle_distance = 0.002f;
	constexpr auto longest_step = 1.0f / 15.0f;

	const auto entry = this->values.try_emplace ( this->get_key ( id, channel ), target );
	const auto step = std::min ( ImGui::GetIO ( ).DeltaTime, longest_step );

	auto& value = entry.first->second;
	value = target + ( value - target ) * std::exp ( -rate * step );

	if ( std::abs ( value - target ) < settle_distance )
	{
		value = target;
	}

	return value;
}

auto c_animator::set ( ImGuiID id, e_channel channel, float value ) -> void
{
	this->values.insert_or_assign ( this->get_key ( id, channel ), value );
}

auto c_animator::get_key ( ImGuiID id, e_channel channel ) -> std::uint64_t
{
	return ( static_cast< std::uint64_t > ( channel ) << 32 ) | id;
}
