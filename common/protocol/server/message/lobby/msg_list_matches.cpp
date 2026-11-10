#include "msg_list_matches.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/dto/match_summary_dto.h"

namespace Protocol::Server::Message::Lobby
{

ListMatches::ListMatches(const std::vector<DTO::MatchSummary> &matches)
	: MessageBase(Opcode::LIST_MATCHES)
	, matches(matches)
{
}

std::vector<uint8_t> ListMatches::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	const uint32_t matches_sz = static_cast<uint32_t>(matches.size());
	Protocol::Helpers::add_uint32_to_buffer(buffer, matches_sz);
	for (const auto &match_summary : matches) {
		match_summary.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<ListMatches> ListMatches::deserialize(Socket &skt)
{
	const uint32_t matches_sz = Protocol::Helpers::recv_uint32(skt);
	std::vector<DTO::MatchSummary> matches;
	for (uint32_t i = 0; i < matches_sz; i++) {
		matches.push_back(DTO::MatchSummary::deserialize(skt));
	}
	return std::make_unique<ListMatches>(matches);
}

const std::vector<DTO::MatchSummary> &ListMatches::get_matches() const
{
	return matches;
}

} // namespace Protocol::Server::Message::Lobby
