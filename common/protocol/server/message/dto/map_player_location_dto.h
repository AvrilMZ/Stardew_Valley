#ifndef MAP_PLAYER_LOCATION_DTO_H
#define MAP_PLAYER_LOCATION_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct PlayerLocation {
	uint16_t id;
	uint16_t map_id;
	math::Coordinate coordinate; // en units por ser entidad movible

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_uint16_to_buffer(buffer, id);
		Protocol::Helpers::add_uint16_to_buffer(buffer, map_id);
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
	}

	static PlayerLocation deserialize(Socket &skt)
	{
		uint16_t id = Protocol::Helpers::recv_uint16(skt);
		uint16_t map_id = Protocol::Helpers::recv_uint16(skt);
		int x = static_cast<int>(Protocol::Helpers::recv_uint32(skt));
		int y = static_cast<int>(Protocol::Helpers::recv_uint32(skt));
		return PlayerLocation{ id, map_id, math::Coordinate(x, y) };
	}

	bool operator==(const PlayerLocation &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MAP_PLAYER_LOCATION_DTO_H
