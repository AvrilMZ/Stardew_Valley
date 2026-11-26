//
// Created by avril on 28/10/26.
//

#include "inventory_slot.h"

namespace domain::inventory
{
bool InventorySlot::empty() const noexcept
{
	return quantity == 0;
}

item::ItemStack InventorySlot::as_stack() const noexcept
{
	return item::ItemStack{ .id = id,
				.quantity = quantity,
				.quality = quality };
}
} // namespace domain::inventory