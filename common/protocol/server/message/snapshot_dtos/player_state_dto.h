#ifndef PLAYER_STATE_DTO_H
#define PLAYER_STATE_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::SnapDTO
{

struct PlayerState {
	uint16_t id;
	uint16_t x;
	uint16_t y;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_uint16_to_buffer(buffer, id);
		Protocol::Helpers::add_uint16_to_buffer(buffer, x);
		Protocol::Helpers::add_uint16_to_buffer(buffer, y);
	}

	static PlayerState deserialize(Socket &skt)
	{
		PlayerState state{};
		state.id = Protocol::Helpers::recv_uint16(skt);
		state.x = Protocol::Helpers::recv_uint16(skt);
		state.y = Protocol::Helpers::recv_uint16(skt);
		return state;
	}
};

} // namespace Protocol::Server::Message::SnapDTO

#endif // PLAYER_STATE_DTO_H
