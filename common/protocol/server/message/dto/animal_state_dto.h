#ifndef ANIMAL_STATE_DTO_H
#define ANIMAL_STATE_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/direction.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct AnimalState {
	std::string species; // id del animal ("cow", "chicken")
	math::Coordinate coordinate;
	common::Direction direction;
	bool is_moving;
	bool ready;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer,
								species);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		buffer.push_back(static_cast<uint8_t>(direction));
		buffer.push_back(static_cast<uint8_t>(is_moving));
		buffer.push_back(static_cast<uint8_t>(ready));
	}

	static AnimalState deserialize(Socket &skt)
	{
		std::string species = Protocol::Helpers::recv_str_with_len(skt);
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		uint8_t direction = Protocol::Helpers::recv_uint8(skt);
		uint8_t is_moving = Protocol::Helpers::recv_uint8(skt);
		uint8_t ready = Protocol::Helpers::recv_uint8(skt);
		return AnimalState{ species, math::Coordinate(x, y),
				    static_cast<common::Direction>(direction),
				    static_cast<bool>(is_moving),
				    static_cast<bool>(ready) };
	}

	bool operator==(const AnimalState &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // ANIMAL_STATE_DTO_H
