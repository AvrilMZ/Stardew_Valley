#ifndef COMMON_GIFT_CANCELLED_H
#define COMMON_GIFT_CANCELLED_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

/**
 * La oferta de regalo pendiente ya no existe (por ejemplo, porque
 * quien regalaba se desconectó). El cliente cierra el popup.
 */
class GiftCancelled : public MessageBase {
    public:
	GiftCancelled()
		: MessageBase(Opcode::GIFT_CANCELLED)
	{
	}

	static std::unique_ptr<GiftCancelled> deserialize(Socket &)
	{
		return std::make_unique<GiftCancelled>();
	}
};

} // namespace Protocol::Server::Message

#endif // COMMON_GIFT_CANCELLED_H
