#ifndef COMMON_CLIENT_CONTAINER_CLOSE_H
#define COMMON_CLIENT_CONTAINER_CLOSE_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

/**
 * @brief Se envía al servidor para indicar que el jugador cerró la
 * ventana para mover ítems entre cofre e inventario, por lo que se
 * debe cerrar el cofre.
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

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_CONTAINER_CLOSE_H
