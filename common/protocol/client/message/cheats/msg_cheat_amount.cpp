#include "msg_cheat_amount.h"

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Cheats
{

CheatAmount::CheatAmount(Opcode opcode, int32_t amount)
	: MessageBase(opcode)
	, amount(amount)
{
}

std::vector<uint8_t> CheatAmount::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_uint32_to_buffer(buffer,
						static_cast<uint32_t>(amount));
	return buffer;
}

std::unique_ptr<CheatAmount> CheatAmount::deserialize(Socket &skt,
						      Opcode opcode)
{
	int32_t amount =
		static_cast<int32_t>(Protocol::Helpers::recv_uint32(skt));
	return std::make_unique<CheatAmount>(opcode, amount);
}

int32_t CheatAmount::get_amount() const
{
	return amount;
}

} // namespace Protocol::Client::Message::Cheats
