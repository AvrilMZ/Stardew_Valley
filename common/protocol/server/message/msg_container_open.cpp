#include "msg_container_open.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"

namespace Protocol::Server::Message
{

ContainerOpen::ContainerOpen(const std::vector<DTO::ItemSlot> &inventory)
	: MessageBase(Opcode::CONTAINER_OPEN)
	, inventory(inventory)
{
}

std::vector<uint8_t> ContainerOpen::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(static_cast<uint8_t>(inventory.size()));
	for (const auto &item : inventory) {
		item.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<ContainerOpen> ContainerOpen::deserialize(Socket &skt)
{
	uint8_t inv_sz = Protocol::Helpers::recv_uint8(skt);
	std::vector<DTO::ItemSlot> inventory;
	for (uint8_t i = 0; i < inv_sz; i++) {
		inventory.push_back(DTO::ItemSlot::deserialize(skt));
	}
	return std::make_unique<ContainerOpen>(inventory);
}

const std::vector<DTO::ItemSlot> &ContainerOpen::get_inventory() const
{
	return inventory;
}

} // namespace Protocol::Server::Message
