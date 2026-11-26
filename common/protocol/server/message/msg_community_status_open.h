#ifndef COMMON_COMMUNITY_STATUS_OPEN_H
#define COMMON_COMMUNITY_STATUS_OPEN_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class CommunityStatusOpen : public MessageBase {
    public:
	CommunityStatusOpen()
		: MessageBase(Opcode::COMMUNITY_STATUS_OPEN)
	{
	}

	static std::unique_ptr<CommunityStatusOpen> deserialize(Socket &)
	{
		return std::make_unique<CommunityStatusOpen>();
	}
};

} // namespace Protocol::Server::Message

#endif // COMMON_COMMUNITY_STATUS_OPEN_H
