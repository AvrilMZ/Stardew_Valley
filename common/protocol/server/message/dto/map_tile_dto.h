#ifndef MAP_TILE_DTO_H
#define MAP_TILE_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct MapTile {
	math::Coordinate coordinate;
	uint32_t path_index;
	uint32_t sprite_x;
	uint32_t sprite_y;
	uint32_t sprite_width;
	uint32_t sprite_height;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, path_index);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_width);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_height);
	}

	static MapTile deserialize(Socket &skt)
	{
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		math::Coordinate coordinate(x, y);
		uint32_t path_index = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_x = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_y = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_width = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_height = Protocol::Helpers::recv_uint32(skt);
		return MapTile{ coordinate, path_index,	  sprite_x,
				sprite_y,   sprite_width, sprite_height };
	}

	bool operator==(const MapTile &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MAP_TILE_DTO_H
