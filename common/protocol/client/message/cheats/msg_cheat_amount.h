#ifndef MSG_CHEAT_AMOUNT_H
#define MSG_CHEAT_AMOUNT_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Cheats
{

/**
 * @brief Cheat con una cantidad (vida, energía, oro).
 *
 * Una sola clase para los cheats que llevan un número.
 * La cantidad tiene signo para poder quitar oro.
 */
class CheatAmount : public MessageBase {
    private:
	int32_t amount;

    public:
	CheatAmount(Opcode opcode, int32_t amount);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<CheatAmount> deserialize(Socket &skt,
							Opcode opcode);

	int32_t get_amount() const;
};

} // namespace Protocol::Client::Message::Cheats

#endif // MSG_CHEAT_AMOUNT_H
