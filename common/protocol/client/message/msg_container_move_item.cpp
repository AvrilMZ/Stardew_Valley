#include "msg_container_move_item.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

ContainerMoveItem::ContainerMoveItem(Side from_side, uint8_t from_slot,
				     Side to_side, uint8_t to_slot,
				     uint8_t quantity)
	: MessageBase(Opcode::CONTAINER_MOVE_ITEM)
	, from_side_(from_side)
	, from_slot_(from_slot)
	, to_side_(to_side)
	, to_slot_(to_slot)
	, quantity_(quantity)
{
}

std::vector<uint8_t> ContainerMoveItem::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(static_cast<uint8_t>(from_side_));
	buffer.push_back(from_slot_);
	buffer.push_back(static_cast<uint8_t>(to_side_));
	buffer.push_back(to_slot_);
	buffer.push_back(quantity_);
	return buffer;
}

std::unique_ptr<ContainerMoveItem> ContainerMoveItem::deserialize(Socket &skt)
{
	uint8_t from_side = Protocol::Helpers::recv_uint8(skt);
	uint8_t from_slot = Protocol::Helpers::recv_uint8(skt);
	uint8_t to_side = Protocol::Helpers::recv_uint8(skt);
	uint8_t to_slot = Protocol::Helpers::recv_uint8(skt);
	uint8_t quantity = Protocol::Helpers::recv_uint8(skt);
	return std::make_unique<ContainerMoveItem>(static_cast<Side>(from_side),
						   from_slot,
						   static_cast<Side>(to_side),
						   to_slot, quantity);
}

ContainerMoveItem::Side ContainerMoveItem::from_side() const
{
	return from_side_;
}

ContainerMoveItem::Side ContainerMoveItem::to_side() const
{
	return to_side_;
}

uint8_t ContainerMoveItem::from_slot() const
{
	return from_slot_;
}

uint8_t ContainerMoveItem::to_slot() const
{
	return to_slot_;
}

uint8_t ContainerMoveItem::quantity() const
{
	return quantity_;
}

} // namespace Protocol::Client::Message
