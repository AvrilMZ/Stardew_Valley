#include "msg_donate_item.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

DonateItem::DonateItem(const std::string &item_id, uint16_t quantity)
	: MessageBase(Opcode::DONATE_ITEM)
	, item_id(item_id)
	, quantity(quantity)
{
}

std::vector<uint8_t> DonateItem::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, item_id);
	Protocol::Helpers::add_uint16_to_buffer(buffer, quantity);
	return buffer;
}

std::unique_ptr<DonateItem> DonateItem::deserialize(Socket &skt)
{
	const std::string item_id = Protocol::Helpers::recv_str_with_len(skt);
	uint16_t quantity = Protocol::Helpers::recv_uint16(skt);
	return std::make_unique<DonateItem>(item_id, quantity);
}

const std::string &DonateItem::get_item_id() const
{
	return item_id;
}

uint16_t DonateItem::get_quantity() const
{
	return quantity;
}

} // namespace Protocol::Client::Message
