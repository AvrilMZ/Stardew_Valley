#ifndef COMMON_SERVER_LIST_MATCHES_MSG_H
#define COMMON_SERVER_LIST_MATCHES_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/match_summary_dto.h"

namespace Protocol::Server::Message::Lobby
{

class ListMatches : public MessageBase {
    private:
	const std::vector<DTO::MatchSummary> matches;

    public:
	explicit ListMatches(const std::vector<DTO::MatchSummary> &matches);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ListMatches> deserialize(Socket &skt);

	const std::vector<DTO::MatchSummary> &get_matches() const;
};

} // namespace Protocol::Server::Message::Lobby

#endif // COMMON_SERVER_LIST_MATCHES_MSG_H
