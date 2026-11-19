#ifndef COMMON_JOIN_MATCH_RESULT_MSG_H
#define COMMON_JOIN_MATCH_RESULT_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "join_match_status.h"
#include "common/socket.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message::Lobby
{

class JoinMatchResult : public MessageBase {
    private:
	const JoinMatchStatus status;

    public:
	explicit JoinMatchResult(JoinMatchStatus status);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<JoinMatchResult> deserialize(Socket &skt);

	JoinMatchStatus get_status() const;
};

} // namespace Protocol::Server::Message::Lobby

#endif // COMMON_JOIN_MATCH_RESULT_MSG_H
