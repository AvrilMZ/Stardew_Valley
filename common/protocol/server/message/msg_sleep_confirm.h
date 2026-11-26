#ifndef COMMON_SLEEP_CONFIRM_H
#define COMMON_SLEEP_CONFIRM_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class SleepConfirm : public MessageBase {
    public:
	SleepConfirm()
		: MessageBase(Opcode::SLEEP_CONFIRM)
	{
	}

	static std::unique_ptr<SleepConfirm> deserialize(Socket &)
	{
		return std::make_unique<SleepConfirm>();
	}
};

} // namespace Protocol::Server::Message

#endif // COMMON_SLEEP_CONFIRM_H
