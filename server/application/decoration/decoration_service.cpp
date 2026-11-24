//
// Lógica de colocación de muebles y objetos decorativos.
//

#include "decoration_service.h"

#include <memory>
#include <utility>

#include "server/domain/decoration/placeable.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/map_element.h"

namespace application::decoration
{
namespace
{
bool is_decoration_map(const domain::world::MapType type) noexcept
{
	return type == domain::world::MapType::Farm ||
	       type == domain::world::MapType::HomeInterior;
}
} // namespace

DecorationService::DecorationService(player::PlayerManager &players,
				     const item::ItemRegistry &items,
				     domain::world::World &world)
	: players_(players)
	, items_(items)
	, world_(world)
{
}

PlacementResult
DecorationService::place_selected(const core::PlayerId player_id,
				  const math::Coordinate &target)
{
	const domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return failure(PlacementStatus::PlayerNotFound);
	}

	return place(player_id, player->get_selected_slot(), target);
}

PlacementResult
DecorationService::place_selected_item(const core::PlayerId player_id,
				       const math::Coordinate &target)
{
	return place_selected(player_id, target);
}

PlacementResult DecorationService::place(const core::PlayerId player_id,
					 const math::Coordinate &target)
{
	return place_selected(player_id, target);
}

PlacementResult DecorationService::place(const core::PlayerId player_id,
					 const std::size_t slot,
					 const math::Coordinate &target)
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return failure(PlacementStatus::PlayerNotFound);
	}

	PlacementStatus status{};
	if (resolve_source(*player, slot, status) == nullptr) {
		return failure(status);
	}

	domain::world::Map *map =
		world_.find_map(player->get_position().map_id);
	if (map == nullptr || !is_decoration_map(map->get_type())) {
		return failure(PlacementStatus::InvalidMap);
	}
	if (!map->in_bounds(target)) {
		return failure(PlacementStatus::OutOfBounds);
	}
	if (!map->can_place_placeable(target)) {
		return failure(PlacementStatus::Occupied);
	}

	const domain::world::MapPosition position{ .map_id = map->get_id(),
						    .coordinate = target };
	return commit_placement(*player, *map, slot,
				player->get_inventory().at(slot).id, position);
}

const domain::item::Item *
DecorationService::resolve_source(const domain::player::Player &player,
				  const std::size_t slot,
				  PlacementStatus &status) const
{
	const domain::inventory::Inventory &inventory = player.get_inventory();
	if (slot >= inventory.capacity() || inventory.at(slot).empty()) {
		status = PlacementStatus::EmptySlot;
		return nullptr;
	}

	const domain::item::Item *definition =
		items_.find(inventory.at(slot).id);
	if (definition->category != domain::item::ItemCategory::Decoration) {
		status = PlacementStatus::NotDecoration;
		return nullptr;
	}
	return definition;
}

PlacementResult DecorationService::commit_placement(
	domain::player::Player &player, domain::world::Map &map,
	const std::size_t slot, const core::ItemId item_id,
	const domain::world::MapPosition &position) const
{
	const core::PlaceableId placeable_id = world_.next_placeable_id();
	auto placeable = std::make_unique<domain::decoration::Placeable>(
		placeable_id, item_id, position);
	if (!map.add_placeable(std::move(placeable))) {
		return failure(PlacementStatus::RegistrationFailed);
	}

	// El item sólo se consume después de que el objeto quedó registrado.
	if (player.get_inventory().remove(slot, 1) != 1) {
		(void)map.remove_placeable(placeable_id);
		return failure(PlacementStatus::InventoryUpdateFailed);
	}

	map.add_cell(domain::world::MapCell{
		.position = position.coordinate,
		.properties = TileProperties{ .walkable = false },
	});

	PlacementResult result;
	result.status = PlacementStatus::Ok;
	result.placed = true;
	result.placeable_id = placeable_id;
	result.item_id = item_id;
	result.position = position;
	return result;
}

PlacementResult
DecorationService::failure(const PlacementStatus status) noexcept
{
	PlacementResult result;
	result.status = status;
	return result;
}
} // namespace application::decoration
