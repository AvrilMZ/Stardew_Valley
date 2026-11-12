#ifndef COMMON_MARKET_STOCK_MSG_H
#define COMMON_MARKET_STOCK_MSG_H

#include <memory>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class Stock : public MessageBase {
    public:
	Stock()
		: MessageBase(Opcode::STOCK)
	{
	}

	static std::unique_ptr<Stock> deserialize(Socket &)
	{
		return std::make_unique<Stock>();
	}
};

} // namespace Protocol::Client::Message

#endif // COMMON_MARKET_STOCK_MSG_H
