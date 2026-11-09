#ifndef COMMON_CLIENT_LIST_MATCHES_MSG_H
#define COMMON_CLIENT_LIST_MATCHES_MSG_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Lobby
{

class ListMatches : public MessageBase {
    public:
	ListMatches()
		: MessageBase(Opcode::LIST_MATCHES)
	{
	}

	static std::unique_ptr<ListMatches> deserialize(Socket &)
	{
		return std::make_unique<ListMatches>();
	}
};

} // namespace Protocol::Client::Message::Lobby

#endif // COMMON_CLIENT_LIST_MATCHES_MSG_H
