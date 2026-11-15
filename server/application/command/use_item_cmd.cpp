//
// Created by avril on 28/10/26.
//

#include "use_item_cmd.h"

#include "server/application/farming/farm_service.h"

namespace application::command
{
UseItemCommand::UseItemCommand(const core::PlayerId id,
				inventory::InventoryService &inventory,
				const math::Coordinate &target,
				farming::FarmService *farm)
	: id_(id)
	, inventory_(inventory)
	, target_(target)
	, farm_(farm)
{
}

void UseItemCommand::execute()
{
	if (farm_ != nullptr &&
	    farm_->use_selected_tool(id_, target_).handled) {
		return;
	}

	(void)inventory_.use_selected(id_);
}
} // namespace application::command
