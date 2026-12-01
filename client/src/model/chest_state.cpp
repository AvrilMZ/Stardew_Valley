#include "chest_state.h"

#include <vector>

ChestState::ChestState()
	: opened(false)
	, chest_tile(0, 0)
{
}

bool ChestState::is_open() const
{
	return opened;
}

void ChestState::open(const math::Coordinate &tile,
		      const std::vector<InventorySlot> &new_slots)
{
	chest_tile = tile;
	slots = new_slots;
	opened = true;
}

void ChestState::close()
{
	opened = false;
	slots.clear();
}

const math::Coordinate &ChestState::tile() const
{
	return chest_tile;
}

std::size_t ChestState::size() const
{
	return slots.size();
}

const InventorySlot &ChestState::slot(std::size_t index) const
{
	return slots.at(index);
}
