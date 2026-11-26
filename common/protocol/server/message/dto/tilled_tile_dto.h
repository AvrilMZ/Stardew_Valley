#ifndef TILLED_TILE_DTO_H
#define TILLED_TILE_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct TilledTile {
	math::Coordinate coordinate;
	std::string crop_id{ "" }; // "" es suelo cavado sin cultivo
	uint8_t stage{ 0 };
	bool needs_water{ false }; // para mostrar asset de riego
	bool watered{ false }; // para distinguir entre tierra seca y húmeda

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer,
								crop_id);
		buffer.push_back(stage);
		buffer.push_back(static_cast<uint8_t>(needs_water));
		buffer.push_back(static_cast<uint8_t>(watered));
	}

	static TilledTile deserialize(Socket &skt)
	{
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		math::Coordinate coordinate(x, y);
		std::string crop_id = Protocol::Helpers::recv_str_with_len(skt);
		uint8_t stage = Protocol::Helpers::recv_uint8(skt);
		uint8_t needs_water_byte = Protocol::Helpers::recv_uint8(skt);
		bool needs_water = static_cast<bool>(needs_water_byte);
		uint8_t watered_byte = Protocol::Helpers::recv_uint8(skt);
		bool watered = static_cast<bool>(watered_byte);
		return TilledTile{ coordinate, crop_id, stage, needs_water,
				   watered };
	}

	bool operator==(const TilledTile &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // TILLED_TILE_DTO_H
