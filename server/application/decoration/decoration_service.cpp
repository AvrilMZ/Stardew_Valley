//
// Lógica de colocación de muebles y objetos decorativos.
//

#include "decoration_service.h"

#include <memory>
#include <utility>
#include <vector>

#include "../../domain/world/map/tile_units.h"
#include "server/domain/decoration/chest.h"
#include "server/domain/decoration/placeable.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map/map_element.h"

namespace application::decoration
{
using domain::world::TileUnits;
const core::ItemId CHEST_ITEM_ID{ "chest" };

DecorationService::DecorationService(player::PlayerManager &players,
				     const item::ItemRegistry &items,
				     domain::world::World &world)
	: players_(players)
	, items_(items)
	, world_(world)
{
}

domain::inventory::Inventory *
DecorationService::restore(const core::MapId map_id,
			   const math::Coordinate &position,
			   const core::ItemId &type)
{
	domain::world::Map *map = world_.find_map(map_id);
	if (map == nullptr) {
		return nullptr;
	}
	std::unique_ptr<domain::decoration::Placeable> placeable =
		make_placeable(world_.next_placeable_id(), type,
			       domain::world::MapPosition{ .map_id = map_id,
							   .coordinate =
								   position });

	// Se guarda el puntero al cofre antes de mover el placeable al mapa.
	auto *chest =
		dynamic_cast<domain::decoration::Chest *>(placeable.get());
	if (!map->add_placeable(std::move(placeable))) {
		return nullptr;
	}
	map->add_cell(decoration_cell(position));
	if (chest == nullptr) {
		return nullptr;
	}
	return &chest->get_inventory();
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
	if (is_tile_occupied_by_player(map->get_id(), target) ||
	    !map->can_place_placeable(target)) {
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
	auto placeable = make_placeable(placeable_id, item_id, position);
	if (!map.add_placeable(std::move(placeable))) {
		return failure(PlacementStatus::RegistrationFailed);
	}

	// El item sólo se consume después de que el objeto quedó registrado.
	if (player.get_inventory().remove(slot, 1) != 1) {
		(void)map.remove_placeable(placeable_id);
		map.remove_cell(decoration_cell(position.coordinate));
		return failure(PlacementStatus::InventoryUpdateFailed);
	}

	map.add_cell(decoration_cell(position.coordinate));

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

PickupResult
DecorationService::pickup_failure(const PickupStatus status) noexcept
{
	PickupResult result;
	result.status = status;
	return result;
}

PickupStatus DecorationService::validate_pickup(
	const domain::player::Player &player, const math::Coordinate &target,
	domain::world::Map *&map,
	const domain::decoration::Placeable *&placed) const noexcept
{
	map = nullptr;
	placed = nullptr;

	// Se recoge con el slot seleccionado vacío.
	if (player.get_selected_item() != nullptr) {
		return PickupStatus::NotEmptySlot;
	}

	map = world_.find_map(player.get_position().map_id);
	if (map == nullptr || !is_decoration_map(map->get_type())) {
		return PickupStatus::InvalidMap;
	}
	if (!map->in_bounds(target)) {
		return PickupStatus::OutOfBounds;
	}

	placed = map->placeable_at(target);
	if (placed == nullptr) {
		return PickupStatus::NoPlaceable;
	}
	return PickupStatus::Ok;
}

bool DecorationService::stage_pickup_items(
	domain::inventory::Inventory &inventory, const core::ItemId &item_id,
	const domain::decoration::Placeable &placed) const
{
	const auto *chest =
		dynamic_cast<const domain::decoration::Chest *>(&placed);
	const std::vector<domain::inventory::InventorySlot> snapshot =
		take_snapshot(inventory);
	const bool was_changed = inventory.has_changed();

	// Se prueba la operación completa y se revierte si algo no cabe: ni el
	// objeto ni su contenido se pierden.
	bool fits = chest == nullptr || add_chest_contents(inventory, *chest);
	if (fits) {
		const domain::item::Item *definition = items_.find(item_id);
		fits = inventory.add({ .id = item_id, .quantity = 1 },
				     stack_limit(definition)) == 0;
	}
	if (!fits) {
		restore_snapshot(inventory, snapshot, was_changed);
	}
	return fits;
}

bool DecorationService::commit_pickup(
	domain::world::Map &map, const domain::decoration::Placeable &placed,
	const math::Coordinate &target, PickupResult &result) const noexcept
{
	const core::PlaceableId placeable_id = placed.get_id();
	const core::ItemId item_id = placed.get_type();
	if (!map.remove_placeable(placeable_id)) {
		return false;
	}
	map.remove_cell(decoration_cell(target));

	result.status = PickupStatus::Ok;
	result.picked_up = true;
	result.placeable_id = placeable_id;
	result.item_id = item_id;
	result.position = domain::world::MapPosition{
		.map_id = map.get_id(),
		.coordinate = target,
	};
	return true;
}

PickupResult DecorationService::pick_up(const core::PlayerId player_id,
					const math::Coordinate &target)
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return pickup_failure(PickupStatus::PlayerNotFound);
	}

	domain::world::Map *map = nullptr;
	const domain::decoration::Placeable *placed = nullptr;
	const PickupStatus status =
		validate_pickup(*player, target, map, placed);
	if (status != PickupStatus::Ok) {
		return pickup_failure(status);
	}

	if (!stage_pickup_items(player->get_inventory(), placed->get_type(),
				*placed)) {
		return pickup_failure(PickupStatus::NoSpace);
	}

	PickupResult result;
	if (!commit_pickup(*map, *placed, target, result)) {
		return pickup_failure(PickupStatus::RegistrationFailed);
	}
	return result;
}

bool DecorationService::is_tile_occupied_by_player(
	const core::MapId map_id, const math::Coordinate &target) const
{
	// La decoración bloquea toda la tile, así que no puede colocarse sobre
	// un jugador que la esté tocando aunque su tile "mayoritaria" sea otra.
	const math::Coordinate target_units = TileUnits::origin(target);
	for (const domain::player::Player *other : players_.all()) {
		if (other != nullptr &&
		    other->get_position().map_id == map_id &&
		    TileUnits::overlaps(other->get_units(), target_units)) {
			return true;
		}
	}
	return false;
}

bool DecorationService::is_decoration_map(
	const domain::world::MapType type) noexcept
{
	return type == domain::world::MapType::Farm ||
	       type == domain::world::MapType::HomeInterior;
}

std::uint16_t
DecorationService::stack_limit(const domain::item::Item *definition) noexcept
{
	if (definition != nullptr) {
		return definition->max_stack;
	}
	return domain::item::MAX_STACK_SIZE;
}

std::unique_ptr<domain::decoration::Placeable>
DecorationService::make_placeable(const core::PlaceableId id,
				  const core::ItemId &item_id,
				  const domain::world::MapPosition &position)
{
	if (item_id == CHEST_ITEM_ID) {
		return std::make_unique<domain::decoration::Chest>(id,
								   position);
	}
	return std::make_unique<domain::decoration::Placeable>(id, item_id,
							       position);
}

domain::world::MapCell
DecorationService::decoration_cell(const math::Coordinate &position) noexcept
{
	return domain::world::MapCell{
		.position = position,
		.properties = TileProperties{ .walkable = false },
	};
}

std::vector<domain::inventory::InventorySlot>
DecorationService::take_snapshot(const domain::inventory::Inventory &inventory)
{
	std::vector<domain::inventory::InventorySlot> snapshot;
	snapshot.reserve(inventory.capacity());
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		snapshot.push_back(inventory.at(slot));
	}
	return snapshot;
}

void DecorationService::restore_snapshot(
	domain::inventory::Inventory &inventory,
	const std::vector<domain::inventory::InventorySlot> &snapshot,
	const bool was_changed) noexcept
{
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		inventory.at(slot) = snapshot[slot];
	}
	inventory.set_changed(was_changed);
}

bool DecorationService::add_chest_contents(
	domain::inventory::Inventory &inventory,
	const domain::decoration::Chest &chest)
{
	const auto &contents = chest.get_inventory();
	for (std::size_t slot = 0; slot < contents.capacity(); ++slot) {
		const domain::inventory::InventorySlot &source =
			contents.at(slot);
		if (source.empty()) {
			continue;
		}
		if (inventory.add(source.as_stack(), source.max_stack) != 0) {
			return false;
		}
	}
	return true;
}
} // namespace application::decoration
