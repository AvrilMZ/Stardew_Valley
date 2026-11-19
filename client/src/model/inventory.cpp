#include "inventory.h"

std::size_t Inventory::size() const
{
	return slots.size();
}

const InventorySlot &Inventory::slot(std::size_t index) const
{
	return slots.at(index);
}

std::size_t Inventory::get_selected() const
{
	return selected;
}

void Inventory::set_slot(std::size_t index, const std::string &item_id,
			 uint16_t quantity, Quality quality)
{
	slots.at(index) = { item_id, quantity, quality };
}

void Inventory::select(std::size_t index)
{
	if (index < slots.size())
		selected = index;
}
