#include "msg_player_inventory.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"

namespace Protocol::Server::Message
{

PlayerInventory::PlayerInventory(uint8_t selected_slot,
				 const std::vector<ItemSlot> &inventory)
	: MessageBase(Opcode::PLAYER_INVENTORY)
	, selected_slot(selected_slot)
	, inventory(inventory)
{
}

std::vector<uint8_t> PlayerInventory::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(selected_slot);
	buffer.push_back(static_cast<uint8_t>(inventory.size()));
	for (const auto &item : inventory) {
		item.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<PlayerInventory> PlayerInventory::deserialize(Socket &skt)
{
	uint8_t selected_slot = Protocol::Helpers::recv_uint8(skt);
	uint8_t inv_sz = Protocol::Helpers::recv_uint8(skt);
	std::vector<ItemSlot> inventory;
	for (uint8_t i = 0; i < inv_sz; i++) {
		inventory.push_back(ItemSlot::deserialize(skt));
	}
	return std::make_unique<PlayerInventory>(selected_slot, inventory);
}

uint8_t PlayerInventory::get_selected_slot() const
{
	return selected_slot;
}

const std::vector<DTO::ItemSlot> &PlayerInventory::get_inventory() const
{
	return inventory;
}

}
