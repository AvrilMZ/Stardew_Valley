#ifndef MAP_ELEMENT_TILE_DTO_H
#define MAP_ELEMENT_TILE_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"

namespace Protocol::Server::Message::DTO
{

struct MapElementTile {
	MapTile tile;
	// Caja física de interacción, en tiles.
	uint32_t footprint_width{ 1 };
	uint32_t footprint_height{ 1 };
	uint32_t footprint_offset_x{ 0 };
	uint32_t footprint_offset_y{ 0 };

	void serialize(std::vector<uint8_t> &buffer) const
	{
		tile.serialize(buffer);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_width);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_height);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_offset_x);
		Protocol::Helpers::add_uint32_to_buffer(buffer,
							footprint_offset_y);
	}

	static MapElementTile deserialize(Socket &skt)
	{
		const MapTile tile = MapTile::deserialize(skt);
		uint32_t footprint_width = Protocol::Helpers::recv_uint32(skt);
		uint32_t footprint_height = Protocol::Helpers::recv_uint32(skt);
		uint32_t footprint_offset_x =
			Protocol::Helpers::recv_uint32(skt);
		uint32_t footprint_offset_y =
			Protocol::Helpers::recv_uint32(skt);
		return MapElementTile{ tile, footprint_width, footprint_height,
				       footprint_offset_x, footprint_offset_y };
	}

	bool operator==(const MapElementTile &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MAP_ELEMENT_TILE_DTO_H
