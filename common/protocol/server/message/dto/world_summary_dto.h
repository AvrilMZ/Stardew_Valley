#ifndef WORLD_SUMMARY_DTO_H
#define WORLD_SUMMARY_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct WorldSummary {
	std::string name;
	uint32_t max_players;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
		Protocol::Helpers::add_uint32_to_buffer(buffer, max_players);
	}

	static WorldSummary deserialize(Socket &skt)
	{
		std::string name = Protocol::Helpers::recv_str_with_len(skt);
		uint32_t max_players = Protocol::Helpers::recv_uint32(skt);
		return WorldSummary{ name, max_players };
	}

	bool operator==(const WorldSummary &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // WORLD_SUMMARY_DTO_H
