#ifndef PLAYER_STATE_DTO_H
#define PLAYER_STATE_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/direction.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct PlayerState {
	uint16_t id;
	math::Coordinate coordinate;
	common::Direction direction;
	bool is_moving;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint16_to_buffer(buffer, id);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		buffer.push_back(static_cast<uint8_t>(direction));
		buffer.push_back(static_cast<uint8_t>(is_moving));
	}

	static PlayerState deserialize(Socket &skt)
	{
		PlayerState state{};
		uint16_t id = Protocol::Helpers::recv_uint16(skt);
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		uint8_t direction = Protocol::Helpers::recv_uint8(skt);
		uint8_t is_moving = Protocol::Helpers::recv_uint8(skt);
		state.id = id;
		state.coordinate = math::Coordinate(x, y);
		state.direction = static_cast<common::Direction>(direction);
		state.is_moving = static_cast<bool>(is_moving);
		return state;
	}

	bool operator==(const PlayerState &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // PLAYER_STATE_DTO_H
