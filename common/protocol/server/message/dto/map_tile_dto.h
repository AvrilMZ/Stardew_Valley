#ifndef MAP_TILE_DTO_H
#define MAP_TILE_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct MapTile {
	math::Coordinate coordinate;
	uint32_t asset_id;
	uint32_t sprite_x;
	uint32_t sprite_y;
	uint32_t sprite_width;
	uint32_t sprite_height;
	std::string item_id;

	// Caja física de interacción, en tiles.
	uint32_t footprint_width{ 1 };
	uint32_t footprint_height{ 1 };
	uint32_t footprint_offset_x{ 0 };
	uint32_t footprint_offset_y{ 0 };

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, asset_id);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_width);
		Protocol::Helpers::add_uint32_to_buffer(buffer, sprite_height);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer,
								item_id);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_width);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_height);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_offset_x);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_offset_y);
	}

	static MapTile deserialize(Socket &skt)
	{
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		math::Coordinate coordinate(x, y);
		uint32_t asset_id = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_x = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_y = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_width = Protocol::Helpers::recv_uint32(skt);
		uint32_t sprite_height = Protocol::Helpers::recv_uint32(skt);
		std::string item_id = Protocol::Helpers::recv_str_with_len(skt);
		uint32_t footprint_width = Protocol::Helpers::recv_uint32(skt);
		uint32_t footprint_height = Protocol::Helpers::recv_uint32(skt);
		uint32_t footprint_offset_x =
			Protocol::Helpers::recv_uint32(skt);
		uint32_t footprint_offset_y =
			Protocol::Helpers::recv_uint32(skt);
		return MapTile{ .coordinate = coordinate,
				.asset_id = asset_id,
				.sprite_x = sprite_x,
				.sprite_y = sprite_y,
				.sprite_width = sprite_width,
				.sprite_height = sprite_height,
				.item_id = item_id,
				.footprint_width = footprint_width,
				.footprint_height = footprint_height,
				.footprint_offset_x = footprint_offset_x,
				.footprint_offset_y = footprint_offset_y };
	}

	bool operator==(const MapTile &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MAP_TILE_DTO_H
