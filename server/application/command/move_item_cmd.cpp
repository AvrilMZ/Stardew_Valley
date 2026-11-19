//
// Created by avril on 28/10/26.
//

#include "move_item_cmd.h"

namespace application::command
{
MoveItemCommand::MoveItemCommand(const core::PlayerId id,
				inventory::InventoryService &inventory,
				 const std::size_t from, const std::size_t to)
	: id_(id)
	, inventory_(inventory)
	, from_(from)
	, to_(to)
{
}

void MoveItemCommand::execute()
{
	(void)inventory_.move_item(id_, from_, to_);
}
} // namespace application::command