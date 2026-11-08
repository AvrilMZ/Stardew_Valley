#ifndef MSG_PLAYER_INVENTORY_H
#define MSG_PLAYER_INVENTORY_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/socket.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"

namespace Protocol::Server::Message
{

class PlayerInventory : public MessageBase {
    private:
	using ItemSlot = DTO::ItemSlot;

	uint8_t selected_slot;
	std::vector<ItemSlot> inventory;

    public:
	PlayerInventory(uint8_t selected_slot,
			const std::vector<ItemSlot> &inventory);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<PlayerInventory> deserialize(Socket &skt);

	uint8_t get_selected_slot() const;

	const std::vector<ItemSlot> &get_inventory() const;
};

} // namespace Protocol::Server::Message

#endif // MSG_PLAYER_INVENTORY_H
