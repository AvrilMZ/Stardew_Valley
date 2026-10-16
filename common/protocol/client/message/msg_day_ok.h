#ifndef COMMON_DAY_OK_MSG_H
#define COMMON_DAY_OK_MSG_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class DayOK : public IMessage {
    public:
	DayOK()
		: IMessage(Opcode::DAY_OK)
	{
	}

	static std::unique_ptr<DayOK> deserialize(Socket &)
	{
		return std::make_unique<DayOK>();
	}
};

} // namespace Protocol::Client::Message

#endif // COMMON_DAY_OK_MSG_H
