#ifndef MATCH_SUMMARY_DTO_H
#define MATCH_SUMMARY_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/match_mode.h"
#include "common/socket.h"
#include "common/customization/character.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct MatchSummary {
	std::string id;
	std::string name;
	MatchMode mode;
	Customization::Character character;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, id);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
		buffer.push_back(static_cast<uint8_t>(mode));
		Protocol::Helpers::add_character_to_buffer(buffer, character);
	}

	static MatchSummary deserialize(Socket &skt)
	{
		const std::string id =
			Protocol::Helpers::recv_str_with_len(skt);
		const std::string name =
			Protocol::Helpers::recv_str_with_len(skt);
		const uint8_t mode_byte = Protocol::Helpers::recv_uint8(skt);
		const MatchMode mode = static_cast<MatchMode>(mode_byte);
		const Customization::Character character =
			Protocol::Helpers::recv_character(skt);
		return MatchSummary{ id, name, mode, character };
	}

	bool operator==(const MatchSummary &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MATCH_SUMMARY_DTO_H
