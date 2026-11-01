//
// Created by avril on 28/10/26.
//

#include "use_item_cmd.h"

namespace application::command
{
UseItemCommand::UseItemCommand(inventory::InventoryService &inventory,
			       const core::PlayerId id)
	: inventory_(inventory)
	, id_(id)
{
}

void UseItemCommand::execute()
{
	(void)inventory_.use_selected(id_);
}
} // namespace application::command
