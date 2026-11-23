#include "msg_gift_response.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

GiftResponse::GiftResponse(uint32_t offer_id, bool accepted)
	: MessageBase(Opcode::GIFT_RESPONSE)
	, offer_id(offer_id)
	, accepted(accepted)
{
}

std::vector<uint8_t> GiftResponse::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_uint32_to_buffer(buffer, offer_id);
	buffer.push_back(static_cast<uint8_t>(accepted));
	return buffer;
}

std::unique_ptr<GiftResponse> GiftResponse::deserialize(Socket &skt)
{
	uint32_t offer_id = Protocol::Helpers::recv_uint32(skt);
	uint8_t accepted_byte = Protocol::Helpers::recv_uint8(skt);
	bool accepted = static_cast<bool>(accepted_byte);
	return std::make_unique<GiftResponse>(offer_id, accepted);
}

uint32_t GiftResponse::get_offer_id() const
{
	return offer_id;
}

bool GiftResponse::is_accepted() const
{
	return accepted;
}

} // namespace Protocol::Client::Message
