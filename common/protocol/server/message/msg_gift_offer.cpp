#include "msg_gift_offer.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

GiftOffer::GiftOffer(uint32_t offer_id, const std::string &sender,
		     const std::string &item)
	: MessageBase(Opcode::GIFT_OFFER)
	, offer_id(offer_id)
	, sender(sender)
	, item(item)
{
}

std::vector<uint8_t> GiftOffer::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_uint32_to_buffer(buffer, offer_id);
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, sender);
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, item);
	return buffer;
}

std::unique_ptr<GiftOffer> GiftOffer::deserialize(Socket &skt)
{
	uint32_t offer_id = Protocol::Helpers::recv_uint32(skt);
	const std::string sender = Protocol::Helpers::recv_str_with_len(skt);
	const std::string item = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<GiftOffer>(offer_id, sender, item);
}

uint32_t GiftOffer::get_offer_id() const
{
	return offer_id;
}

const std::string &GiftOffer::get_sender() const
{
	return sender;
}

const std::string &GiftOffer::get_offered_item() const
{
	return item;
}

} // namespace Protocol::Server::Message
