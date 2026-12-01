#include "msg_container_open.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"

namespace Protocol::Server::Message
{

ContainerOpen::ContainerOpen(const math::Coordinate &tile,
			     const std::vector<DTO::ItemSlot> &inventory)
	: MessageBase(Opcode::CONTAINER_OPEN)
	, tile(tile)
	, inventory(inventory)
{
}

std::vector<uint8_t> ContainerOpen::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_uint32_to_buffer(buffer,
						static_cast<uint32_t>(tile.x));
	Protocol::Helpers::add_uint32_to_buffer(buffer,
						static_cast<uint32_t>(tile.y));
	buffer.push_back(static_cast<uint8_t>(inventory.size()));
	for (const auto &item : inventory) {
		item.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<ContainerOpen> ContainerOpen::deserialize(Socket &skt)
{
	uint32_t x = Protocol::Helpers::recv_uint32(skt);
	uint32_t y = Protocol::Helpers::recv_uint32(skt);
	uint8_t inv_sz = Protocol::Helpers::recv_uint8(skt);
	std::vector<DTO::ItemSlot> inventory;
	for (uint8_t i = 0; i < inv_sz; i++) {
		inventory.push_back(DTO::ItemSlot::deserialize(skt));
	}
	return std::make_unique<ContainerOpen>(
		math::Coordinate(static_cast<int>(x), static_cast<int>(y)),
		inventory);
}

const math::Coordinate &ContainerOpen::get_tile() const
{
	return tile;
}

const std::vector<DTO::ItemSlot> &ContainerOpen::get_inventory() const
{
	return inventory;
}

} // namespace Protocol::Server::Message
