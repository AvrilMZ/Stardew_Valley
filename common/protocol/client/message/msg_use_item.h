#ifndef COMMON_USE_ITEM_MSG_H
#define COMMON_USE_ITEM_MSG_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class UseItem : public MessageBase {
    public:
	UseItem()
		: MessageBase(Opcode::USE_ITEM)
	{
	}

	static std::unique_ptr<UseItem> deserialize(Socket &)
	{
		return std::make_unique<UseItem>();
	}
};

} // namespace Protocol::Client::Message

#endif // COMMON_USE_ITEM_MSG_H
