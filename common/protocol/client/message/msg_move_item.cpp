#include <cstdint>
#include <memory>
#include <vector>

#include "msg_move_item.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

MoveItem::MoveItem(uint8_t from, uint8_t to)
	: MessageBase(Opcode::MOVE_ITEM)
	, from(from)
	, to(to)
{
}

std::vector<uint8_t> MoveItem::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(from);
	buffer.push_back(to);
	return buffer;
}

std::unique_ptr<MoveItem> MoveItem::deserialize(Socket &skt)
{
	uint8_t from = Protocol::Helpers::recv_uint8(skt);
	uint8_t to = Protocol::Helpers::recv_uint8(skt);
	return std::make_unique<MoveItem>(from, to);
}

uint8_t MoveItem::get_from() const
{
	return from;
}

uint8_t MoveItem::get_to() const
{
	return to;
}

}
