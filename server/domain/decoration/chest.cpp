//
// Created by avril on 28/10/26.
//

#include "chest.h"

namespace
{
const core::ItemId CHEST_ITEM_ID{ "chest" };
}

namespace domain::decoration
{
Chest::Chest(const core::PlaceableId id, const world::MapPosition position,
	     const std::size_t capacity)
	: Placeable(id, CHEST_ITEM_ID, position)
	, inventory_(capacity)
{
}

inventory::Inventory &Chest::get_inventory() noexcept
{
	return inventory_;
}

const inventory::Inventory &Chest::get_inventory() const noexcept
{
	return inventory_;
}
} // namespace domain::decoration
