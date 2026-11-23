//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_INVENTORY_SLOT_H
#define STARDEW_VALLEY_INVENTORY_SLOT_H
#include <cstdint>

#include "common/quality.h"
#include "server/domain/item/item.h"

namespace domain::inventory
{
class InventorySlot {
    public:
	core::ItemId id{};
	std::uint16_t quantity{ 0 };
	std::uint16_t max_stack{ 1 };
	Quality quality{ Quality::BASE };

	[[nodiscard]] bool empty() const noexcept;
	[[nodiscard]] item::ItemStack as_stack() const noexcept;
};
} // namespace domain::inventory

#endif //STARDEW_VALLEY_INVENTORY_SLOT_H
