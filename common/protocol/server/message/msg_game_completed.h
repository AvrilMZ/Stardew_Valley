#ifndef COMMON_GAME_COMPLETED_H
#define COMMON_GAME_COMPLETED_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class GameCompleted : public MessageBase {
    public:
	GameCompleted()
		: MessageBase(Opcode::GAME_COMPLETED)
	{
	}

	static std::unique_ptr<GameCompleted> deserialize(Socket &)
	{
		return std::make_unique<GameCompleted>();
	}
};

} // namespace Protocol::Server::Message

#endif // COMMON_GAME_COMPLETED_H
