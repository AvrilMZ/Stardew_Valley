#ifndef MATCH_SUMMARY_DTO_H
#define MATCH_SUMMARY_DTO_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/match_mode.h"
#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct MatchSummary {
	std::string code;
	std::string name;
	MatchMode mode;
	std::string character_name;
	// Character character; TODO: Cuando haya customización

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, code);
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
		buffer.push_back(static_cast<uint8_t>(mode));
		Protocol::Helpers::add_string_with_sz_to_buffer(buffer,
								character_name);
	}

	static MatchSummary deserialize(Socket &skt)
	{
		const std::string code =
			Protocol::Helpers::recv_str_with_len(skt);
		const std::string name =
			Protocol::Helpers::recv_str_with_len(skt);
		const uint8_t mode_byte = Protocol::Helpers::recv_uint8(skt);
		const MatchMode mode = static_cast<MatchMode>(mode_byte);
		const std::string character_name =
			Protocol::Helpers::recv_str_with_len(skt);
		return MatchSummary{ code, name, mode, character_name };
	}

	bool operator==(const MatchSummary &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // MATCH_SUMMARY_DTO_H
