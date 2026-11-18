#ifndef MSG_CHEAT_H
#define MSG_CHEAT_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Cheats
{

/**
 * @brief Cheat sin datos: solo viaja el opcode.
 *
 * Una sola clase para todos los cheats sin datos; el opcode dice cuál es.
 */
class Cheat : public MessageBase {
    public:
	explicit Cheat(Opcode opcode)
		: MessageBase(opcode)
	{
	}

	static std::unique_ptr<Cheat> deserialize(Socket &, Opcode opcode)
	{
		return std::make_unique<Cheat>(opcode);
	}
};

} // namespace Protocol::Client::Message::Cheats

#endif // MSG_CHEAT_H
