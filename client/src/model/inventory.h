#ifndef __INVENTORY_H__
#define __INVENTORY_H__

#include <array>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>

#include "common/quality.h"

inline constexpr std::size_t INVENTORY_SLOTS = 9;

// One slot of the inventory
struct InventorySlot {
	std::string item_id;
	uint16_t quantity = 0;
	Quality quality = Quality::BASE;

	bool empty() const
	{
		return quantity == 0;
	}
};

// The player's inventory (9 slots) and the selected slot.
class Inventory {
    private:
	std::array<InventorySlot, INVENTORY_SLOTS> slots;
	std::size_t selected = 0;
	// Tools and the bed: every other item can be given to another player.
	// Not const, so the inventory can still be assigned.
	std::set<std::string> not_giftable;

    public:
	Inventory();

	std::size_t size() const;
	const InventorySlot &slot(std::size_t index) const;
	std::size_t get_selected() const;
	// Whether the selected slot holds something that can be given.
	bool selected_is_giftable() const;

	void set_slot(std::size_t index, const std::string &item_id,
		      uint16_t quantity, Quality quality);
	void select(std::size_t index);
};

#endif // __INVENTORY_H__
