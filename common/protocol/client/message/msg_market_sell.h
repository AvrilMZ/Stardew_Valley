#ifndef COMMON_MARKET_SELL_MSG_H
#define COMMON_MARKET_SELL_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/quality.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class Sell : public MessageBase {
    private:
	const std::string item_id;
	const uint16_t quantity;
	const Quality quality;

    public:
	Sell(const std::string &item_id, uint16_t quantity, Quality quality);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Sell> deserialize(Socket &skt);

	const std::string &get_item_id() const;

	uint16_t get_quantity() const;

	Quality get_quality() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_MARKET_SELL_MSG_H
