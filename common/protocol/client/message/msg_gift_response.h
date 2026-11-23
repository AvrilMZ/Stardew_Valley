#ifndef COMMON_GIFT_RESPONSE_MSG_H
#define COMMON_GIFT_RESPONSE_MSG_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class GiftResponse : public MessageBase {
    private:
	uint32_t offer_id;
	bool accepted;

    public:
	GiftResponse(uint32_t offer_id, bool accepted);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<GiftResponse> deserialize(Socket &skt);

	uint32_t get_offer_id() const;

	bool is_accepted() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_GIFT_RESPONSE_MSG_H
