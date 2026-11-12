#ifndef COMMON_MARKET_BUY_MSG_H
#define COMMON_MARKET_BUY_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class Buy : public MessageBase {
    private:
	const std::string item_id;
	const uint16_t quantity;

    public:
	Buy(const std::string &item_id, uint16_t quantity);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Buy> deserialize(Socket &skt);

	const std::string &get_item_id() const;

	uint16_t get_quantity() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_MARKET_BUY_MSG_H
