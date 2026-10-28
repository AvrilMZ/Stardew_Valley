//
// Created by avril on 28/10/26.
//

#include "select_slot_cmd.h"

namespace application::command
{
SelectSlotCommand::SelectSlotCommand(inventory::InventoryService &inventory,
				     const core::PlayerId id,
				     const std::size_t slot)
	: inventory_(inventory)
	, id_(id)
	, slot_(slot)
{
}

void SelectSlotCommand::execute()
{
	(void)inventory_.select_slot(id_, slot_);
}
} // namespace application::command
