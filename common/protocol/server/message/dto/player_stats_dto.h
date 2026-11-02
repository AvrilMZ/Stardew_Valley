#ifndef PLAYER_STATS_DTO_H
#define PLAYER_STATS_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct Stats {
	uint32_t gold;
	uint32_t health;
	uint32_t max_health;
	uint32_t energy;
	uint32_t max_energy;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_uint32_to_buffer(buffer, gold);
		Protocol::Helpers::add_uint32_to_buffer(buffer, health);
		Protocol::Helpers::add_uint32_to_buffer(buffer, max_health);
		Protocol::Helpers::add_uint32_to_buffer(buffer, energy);
		Protocol::Helpers::add_uint32_to_buffer(buffer, max_energy);
	}

	static Stats deserialize(Socket &skt)
	{
		uint32_t gold = Protocol::Helpers::recv_uint32(skt);
		uint32_t health = Protocol::Helpers::recv_uint32(skt);
		uint32_t max_health = Protocol::Helpers::recv_uint32(skt);
		uint32_t energy = Protocol::Helpers::recv_uint32(skt);
		uint32_t max_energy = Protocol::Helpers::recv_uint32(skt);
		return Stats{ gold, health, max_health, energy, max_energy };
	}

	bool operator==(const Stats &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // PLAYER_STATS_DTO_H
