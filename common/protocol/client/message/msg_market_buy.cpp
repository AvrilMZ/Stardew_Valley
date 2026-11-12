#include "msg_market_buy.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

Buy::Buy(const std::string &item_id, uint16_t quantity)
	: MessageBase(Opcode::BUY)
	, item_id(item_id)
	, quantity(quantity)
{
}

std::vector<uint8_t> Buy::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, item_id);
	Protocol::Helpers::add_uint16_to_buffer(buffer, quantity);
	return buffer;
}

std::unique_ptr<Buy> Buy::deserialize(Socket &skt)
{
	const std::string item_id = Protocol::Helpers::recv_str_with_len(skt);
	uint16_t quantity = Protocol::Helpers::recv_uint16(skt);
	return std::make_unique<Buy>(item_id, quantity);
}

const std::string &Buy::get_item_id() const
{
	return item_id;
}

uint16_t Buy::get_quantity() const
{
	return quantity;
}

} // namespace Protocol::Client::Message
