//
// Created by avril on 2/11/26.
//

#include "farm_service.h"

#include <string_view>

#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/world/map.h"
#include "server/domain/world/map_position.h"

namespace application::farming
{
constexpr std::string_view SHOVEL_TOOL_KIND = "shovel";

FarmService::FarmService(ports::IPlayerManager &players,
			 const item::ItemRegistry &items,
			 domain::world::World &world)
	: players_(players)
	, items_(items)
	, world_(world)
{
}

bool FarmService::till(const core::PlayerId player_id) const
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr || !is_shovel(selected_item(*player))) {
		return false;
	}

	return till_in_front(*player);
}

ToolUseResult FarmService::use_selected_tool(const core::PlayerId player_id) const
{
	ToolUseResult result;
	const domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return result;
	}

	const domain::item::Item *item = selected_item(*player);
	if (!is_shovel(item)) {
		return result;
	}

	result.handled = true;
	result.success = till_in_front(*player);
	return result;
}

const domain::item::Item *
FarmService::selected_item(const domain::player::Player &player) const noexcept
{
	const domain::inventory::InventorySlot *slot =
		player.get_selected_item();
	if (slot == nullptr) {
		return nullptr;
	}

	return items_.find(slot->id);
}

bool FarmService::is_shovel(const domain::item::Item *item) noexcept
{
	return item != nullptr && item->is_tool() &&
	       item->tool_kind.has_value() &&
	       *item->tool_kind == SHOVEL_TOOL_KIND;
}

bool FarmService::till_in_front(const domain::player::Player &player) const
{
	const domain::world::MapPosition &position = player.get_position();
	domain::world::Map *map = world_.find_map(position.map_id);
	if (map == nullptr || !map->is_farm()) {
		return false;
	}

	const math::Coordinate offset =
		core::DirectionUtils::offset(player.get_movement().direction);
	const math::Coordinate target{ position.coordinate.x + offset.x,
				       position.coordinate.y + offset.y };
	return map->till(target);
}
} // namespace application::farming
