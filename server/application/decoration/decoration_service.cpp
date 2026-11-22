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

	domain::inventory::Inventory &inventory = player->get_inventory();
	if (slot >= inventory.capacity()) {
		return failure(PlacementStatus::EmptySlot);
	}

	const domain::inventory::InventorySlot &source = inventory.at(slot);
	if (source.empty()) {
		return failure(PlacementStatus::EmptySlot);
	}

	const domain::item::Item *definition = items_.find(source.id);
	if (definition == nullptr) {
		return failure(PlacementStatus::UnknownItem);
	}
	if (definition->category != domain::item::ItemCategory::Decoration) {
		return failure(PlacementStatus::NotDecoration);
	}

	const domain::world::MapPosition player_position =
		player->get_position();
	domain::world::Map *map = world_.find_map(player_position.map_id);
	if (map == nullptr || !is_decoration_map(map->get_type())) {
		return failure(PlacementStatus::InvalidMap);
	}

	if (!map->in_bounds(target)) {
		return failure(PlacementStatus::OutOfBounds);
	}
	if (!map->can_place_placeable(target)) {
		return failure(PlacementStatus::Occupied);
	}

	const core::ItemId item_id = source.id;
	const core::PlaceableId placeable_id = world_.next_placeable_id();
	const domain::world::MapPosition position{
		.map_id = map->get_id(),
		.coordinate = target,
	};

	auto placeable = std::make_unique<domain::decoration::Placeable>(
		placeable_id, item_id, position);
	if (!map->add_placeable(std::move(placeable))) {
		return failure(PlacementStatus::RegistrationFailed);
	}

	// El item sólo se consume después de que el objeto quedó registrado.
	if (inventory.remove(slot, 1) != 1) {
		(void)map->remove_placeable(placeable_id);
		return failure(PlacementStatus::InventoryUpdateFailed);
	}

	// El mueble ocupa la celda para futuras colocaciones y para el movimiento.
	map->add_cell(domain::world::MapCell{
		.position = target,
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
