#ifndef __CHEST_STATE_H__
#define __CHEST_STATE_H__

#include <cstddef>
#include <vector>

#include "inventory.h"

// The two sides of an open chest: its own slots and the player's inventory.
enum class ChestSide { CHEST, INVENTORY };

// A slot of an open chest: which side and which slot of that side.
struct ChestSlot {
	ChestSide side;
	std::size_t index;
};

// The chest the player has open, if any, and what is inside it.
class ChestState {
    private:
	bool opened;
	std::vector<InventorySlot> slots;

	ChestState(const ChestState &) = delete;
	ChestState &operator=(const ChestState &) = delete;

    public:
	ChestState();

	bool is_open() const;
	void open(const std::vector<InventorySlot> &new_slots);
	void close();

	std::size_t size() const;
	const InventorySlot &slot(std::size_t index) const;

	~ChestState() = default;
};

#endif // __CHEST_STATE_H__
