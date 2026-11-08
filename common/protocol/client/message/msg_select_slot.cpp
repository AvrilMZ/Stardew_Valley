#include <cstdint>
#include <memory>
#include <vector>

#include "msg_select_slot.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

SelectSlot::SelectSlot(uint8_t slot_id)
	: MessageBase(Opcode::SELECT_SLOT)
	, slot_id(slot_id)
{
}

std::vector<uint8_t> SelectSlot::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(slot_id);
	return buffer;
}

std::unique_ptr<SelectSlot> SelectSlot::deserialize(Socket &skt)
{
	uint8_t slot_id = Protocol::Helpers::recv_uint8(skt);
	return std::make_unique<SelectSlot>(slot_id);
}

uint8_t SelectSlot::get_slot() const
{
	return slot_id;
}

}
