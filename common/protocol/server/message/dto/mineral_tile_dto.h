#ifndef MINERAL_TILE_DTO_H
#define MINERAL_TILE_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct MineralTile {
	math::Coordinate coordinate;
	std::string mineral_id;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer,
								mineral_id);
	}

	static MineralTile deserialize(Socket &skt)
	{
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		math::Coordinate coordinate(x, y);
		std::string mineral_id =
			Protocol::Helpers::recv_str_with_len(skt);
		return MineralTile{ coordinate, mineral_id };
	}

	bool operator==(const MineralTile &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MINERAL_TILE_DTO_H
