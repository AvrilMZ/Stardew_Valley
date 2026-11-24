#ifndef COMMON_GIFT_OFFER_H
#define COMMON_GIFT_OFFER_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class GiftOffer : public MessageBase {
    private:
	uint32_t offer_id;
	const std::string sender;
	const std::string item;

    public:
	explicit GiftOffer(uint32_t offer_id, const std::string &sender,
			   const std::string &item);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<GiftOffer> deserialize(Socket &skt);

	uint32_t get_offer_id() const;

	const std::string &get_sender() const;

	const std::string &get_offered_item() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_GIFT_OFFER_H
