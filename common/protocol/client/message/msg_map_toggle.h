#ifndef COMMON_CLIENT_MAP_TOGGLE_H
#define COMMON_CLIENT_MAP_TOGGLE_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

/**
 * @brief Se envía al servidor cuando el jugador abre o cierra el mapa
 * general. Sólo lleva el opcode, para detectar qué acción ocurrió:
 * - MAP_OPEN: desde ese momento, el servidor manda en cada tick dónde
 *   está cada jugador.
 * - MAP_CLOSE: el servidor deja de mandar esa información.
 */
class MapToggle : public MessageBase {
    public:
	explicit MapToggle(Opcode opcode)
		: MessageBase(opcode)
	{
	}

	static std::unique_ptr<MapToggle> deserialize(Socket &, Opcode opcode)
	{
		return std::make_unique<MapToggle>(opcode);
	}
};

} // namespace Protocol::Client::Message

#endif // COMMON_CLIENT_MAP_TOGGLE_H
