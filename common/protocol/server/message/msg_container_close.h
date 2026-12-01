#ifndef COMMON_SERVER_CONTAINER_CLOSE_H
#define COMMON_SERVER_CONTAINER_CLOSE_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

/**
 * @brief Se envía al cliente para indicar que se cerró el cofre, ya
 * sea por click o automáticamente porque el jugador se alejó de él.
 */
class ContainerClose : public MessageBase {
    public:
	ContainerClose()
		: MessageBase(Opcode::CONTAINER_CLOSE)
	{
	}

	static std::unique_ptr<ContainerClose> deserialize(Socket &)
	{
		return std::make_unique<ContainerClose>();
	}
};

} // namespace Protocol::Server::Message

#endif // COMMON_SERVER_CONTAINER_CLOSE_H
