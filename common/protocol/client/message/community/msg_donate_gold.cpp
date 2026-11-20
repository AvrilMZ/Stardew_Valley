#include "msg_donate_gold.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

DonateGold::DonateGold(int32_t amount)
	: MessageBase(Opcode::DONATE_GOLD)
	, amount(amount)
{
}

std::vector<uint8_t> DonateGold::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_uint32_to_buffer(buffer,
						static_cast<uint32_t>(amount));
	return buffer;
}

std::unique_ptr<DonateGold> DonateGold::deserialize(Socket &skt)
{
	int32_t amount =
		static_cast<int32_t>(Protocol::Helpers::recv_uint32(skt));
	return std::make_unique<DonateGold>(amount);
}

int32_t DonateGold::get_amount() const
{
	return amount;
}

} // namespace Protocol::Client::Message
