#ifndef COMMON_CLIENT_MULTIPLAYER_CODE_MSG_H
#define COMMON_CLIENT_MULTIPLAYER_CODE_MSG_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class RequestMultiplayerCode : public MessageBase {
    public:
	RequestMultiplayerCode()
		: MessageBase(Opcode::MULTIPLAYER_CODE)
	{
	}

	static std::unique_ptr<RequestMultiplayerCode> deserialize(Socket &)
	{
		return std::make_unique<RequestMultiplayerCode>();
	}
};

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_MULTIPLAYER_CODE_MSG_H
