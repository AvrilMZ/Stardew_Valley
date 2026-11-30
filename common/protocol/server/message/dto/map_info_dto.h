#ifndef MAP_INFO_DTO_H
#define MAP_INFO_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/map/map_type.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

/**
 * @brief Datos de un mapa para dibujarlo en el mapa general.
 */
struct MapInfo {
	uint16_t id;
	MapType type;
	uint8_t cavern_level; // 0 si el mapa no es caverna
	uint16_t width;
	uint16_t height;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_uint16_to_buffer(buffer, id);
		buffer.push_back(static_cast<uint8_t>(type));
		buffer.push_back(cavern_level);
		Protocol::Helpers::add_uint16_to_buffer(buffer, width);
		Protocol::Helpers::add_uint16_to_buffer(buffer, height);
	}

	static MapInfo deserialize(Socket &skt)
	{
		uint16_t id = Protocol::Helpers::recv_uint16(skt);
		uint8_t type = Protocol::Helpers::recv_uint8(skt);
		uint8_t cavern_level = Protocol::Helpers::recv_uint8(skt);
		uint16_t width = Protocol::Helpers::recv_uint16(skt);
		uint16_t height = Protocol::Helpers::recv_uint16(skt);
		return MapInfo{ id, static_cast<MapType>(type), cavern_level,
				width, height };
	}

	bool operator==(const MapInfo &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MAP_INFO_DTO_H
