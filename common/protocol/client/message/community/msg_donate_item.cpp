#include "msg_donate_item.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

DonateItem::DonateItem(const std::string &item_id, uint16_t quantity,
		       Quality quality)
	: MessageBase(Opcode::DONATE_ITEM)
	, item_id(item_id)
	, quantity(quantity)
	, quality(quality)
{
}

std::vector<uint8_t> DonateItem::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, item_id);
	Protocol::Helpers::add_uint16_to_buffer(buffer, quantity);
	buffer.push_back(static_cast<uint8_t>(quality));
	return buffer;
}

std::unique_ptr<DonateItem> DonateItem::deserialize(Socket &skt)
{
	const std::string item_id = Protocol::Helpers::recv_str_with_len(skt);
	uint16_t quantity = Protocol::Helpers::recv_uint16(skt);
	uint8_t quality_byte = Protocol::Helpers::recv_uint8(skt);
	Quality quality = static_cast<Quality>(quality_byte);
	return std::make_unique<DonateItem>(item_id, quantity, quality);
}

const std::string &DonateItem::get_item_id() const
{
	return item_id;
}

uint16_t DonateItem::get_quantity() const
{
	return quantity;
}

Quality DonateItem::get_quality() const
{
	return quality;
}

} // namespace Protocol::Client::Message
