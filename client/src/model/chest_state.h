#ifndef __CHEST_STATE_H__
#define __CHEST_STATE_H__

#include <cstddef>
#include <vector>

#include "inventory.h"
#include "common/math/coordinate.h"
#include "common/protocol/client/message/msg_container_move_item.h"

// A slot of an open chest: which side (the chest or the player's
// inventory) and which slot of that side.
struct ChestSlot {
	Protocol::Client::Message::ContainerMoveItem::Side side;
	std::size_t index;
};

// The chest the player has open, if any, and what is inside it.
class ChestState {
    private:
	bool opened;
	math::Coordinate chest_tile;
	std::vector<InventorySlot> slots;

	ChestState(const ChestState &) = delete;
	ChestState &operator=(const ChestState &) = delete;

    public:
	ChestState();

	bool is_open() const;
	void open(const math::Coordinate &tile,
		  const std::vector<InventorySlot> &new_slots);
	void close();

	// Only valid while it's open.
	const math::Coordinate &tile() const;
	std::size_t size() const;
	const InventorySlot &slot(std::size_t index) const;

	~ChestState() = default;
};

#endif // __CHEST_STATE_H__
