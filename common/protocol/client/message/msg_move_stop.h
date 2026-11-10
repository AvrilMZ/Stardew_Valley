#ifndef COMMON_MOVE_STOP_MSG_H
#define COMMON_MOVE_STOP_MSG_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class StopMove : public MessageBase {
    public:
	StopMove()
		: MessageBase(Opcode::STOP_MOVE)
	{
	}

	static std::unique_ptr<StopMove> deserialize(Socket &)
	{
		return std::make_unique<StopMove>();
	}
};

} // namespace Protocol::Client::Message

#endif // COMMON_MOVE_STOP_MSG_H
