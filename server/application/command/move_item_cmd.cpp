//
// Created by avril on 28/10/26.
//

#include "move_item_cmd.h"

namespace application::command
{
MoveItemCommand::MoveItemCommand(inventory::InventoryService &inventory,
				 const core::PlayerId id,
				 const std::size_t from, const std::size_t to)
	: inventory_(inventory)
	, id_(id)
	, from_(from)
	, to_(to)
{
}

void MoveItemCommand::execute()
{
	(void)inventory_.move_item(id_, from_, to_);
}
} // namespace application::command