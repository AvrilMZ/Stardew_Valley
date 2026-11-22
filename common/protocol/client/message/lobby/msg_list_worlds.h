#ifndef COMMON_CLIENT_LIST_WORLDS_MSG_H
#define COMMON_CLIENT_LIST_WORLDS_MSG_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Lobby
{

class ListWorlds : public MessageBase {
    public:
	ListWorlds()
		: MessageBase(Opcode::LIST_WORLDS)
	{
	}

	static std::unique_ptr<ListWorlds> deserialize(Socket &)
	{
		return std::make_unique<ListWorlds>();
	}
};

} // namespace Protocol::Client::Message::Lobby

#endif // COMMON_CLIENT_LIST_WORLDS_MSG_H
