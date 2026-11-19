//
// Created by avril on 28/10/26.
//

#include "select_slot_cmd.h"

namespace application::command
{
SelectSlotCommand::SelectSlotCommand(const core::PlayerId id,
				inventory::InventoryService &inventory,
				     const std::size_t slot)
	: id_(id)
	, inventory_(inventory)
	, slot_(slot)
{
}

void SelectSlotCommand::execute()
{
	(void)inventory_.select_slot(id_, slot_);
}
} // namespace application::command
