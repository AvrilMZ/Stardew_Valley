#include "chest_state.h"

#include <vector>

ChestState::ChestState()
	: opened(false)
{
}

bool ChestState::is_open() const
{
	return opened;
}

void ChestState::open(const std::vector<InventorySlot> &new_slots)
{
	slots = new_slots;
	opened = true;
}

void ChestState::close()
{
	opened = false;
	slots.clear();
}

std::size_t ChestState::size() const
{
	return slots.size();
}

const InventorySlot &ChestState::slot(std::size_t index) const
{
	return slots.at(index);
}
