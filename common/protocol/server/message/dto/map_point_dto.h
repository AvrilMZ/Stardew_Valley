#ifndef MAP_POINT_OF_INTEREST_DTO_H
#define MAP_POINT_OF_INTEREST_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/math/coordinate.h"
#include "common/map/point_of_interest_kind.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

/**
 * @brief Un lugar para marcar en el mapa general (cabaña, comerciante,
 * centro comunitario o entrada a la mazmorra).
 *
 * El nombre sólo se completa para comerciantes; en el resto va vacío.
 */
struct PointOfInterest {
	PointOfInterestKind kind;
	uint16_t map_id;
	math::Coordinate coordinate; // en tiles por ser objetos estáticos
	std::string name;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		buffer.push_back(static_cast<uint8_t>(kind));
		Protocol::Helpers::add_uint16_to_buffer(buffer, map_id);
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
	}

	static PointOfInterest deserialize(Socket &skt)
	{
		uint8_t kind = Protocol::Helpers::recv_uint8(skt);
		uint16_t map_id = Protocol::Helpers::recv_uint16(skt);
		int x = static_cast<int>(Protocol::Helpers::recv_uint32(skt));
		int y = static_cast<int>(Protocol::Helpers::recv_uint32(skt));
		std::string name = Protocol::Helpers::recv_str_with_len(skt);
		return PointOfInterest{ static_cast<PointOfInterestKind>(kind),
					map_id, math::Coordinate(x, y), name };
	}

	bool operator==(const PointOfInterest &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MAP_POINT_OF_INTEREST_DTO_H
