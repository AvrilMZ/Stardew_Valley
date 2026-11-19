#ifndef GAME_TIME_DTO_H
#define GAME_TIME_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct GameTime {
	uint32_t day;
	uint8_t hour;
	uint8_t minute;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_uint32_to_buffer(buffer, day);
		buffer.push_back(hour);
		buffer.push_back(minute);
	}

	static GameTime deserialize(Socket &skt)
	{
		uint32_t day = Protocol::Helpers::recv_uint32(skt);
		uint8_t hour = Protocol::Helpers::recv_uint8(skt);
		uint8_t minute = Protocol::Helpers::recv_uint8(skt);
		return GameTime{ day, hour, minute };
	}

	bool operator==(const GameTime &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // GAME_TIME_DTO_H
