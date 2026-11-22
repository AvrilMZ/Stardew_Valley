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
			       farming::FarmService *farm,
			       decoration::DecorationService *decoration)
	: id_(id)
	, inventory_(inventory)
	, target_(target)
	, farm_(farm)
	, decoration_(decoration)
{
}

void UseItemCommand::execute()
{
	if (decoration_ != nullptr) {
		const decoration::PlacementResult placement =
			decoration_->place_selected(id_, target_);
		if (placement.placed) {
			return;
		}
		// Si el slot contiene una decoración, no debe intentar usarla
		// como consumible ni como herramienta.
		switch (placement.status) {
		case decoration::PlacementStatus::PlayerNotFound:
		case decoration::PlacementStatus::EmptySlot:
		case decoration::PlacementStatus::UnknownItem:
		case decoration::PlacementStatus::NotDecoration:
			break;
		default:
			return;
		}
	}

	if (farm_ != nullptr &&
	    farm_->use_selected_tool(id_, target_).handled) {
		return;
	}

	(void)inventory_.use_selected(id_);
}
} // namespace application::command
