#include "decoration_service.h"

#include <memory>
#include <utility>
#include <vector>

#include "server/domain/world/map/tile_units.h"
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
using domain::decoration::Chest;
using domain::decoration::Placeable;
using domain::inventory::Inventory;
using domain::inventory::InventorySlot;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::item::MAX_STACK_SIZE;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapCell;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::TileUnits;
using domain::world::World;

const core::ItemId CHEST_ITEM_ID{ "chest" };

DecorationService::DecorationService(player::PlayerManager &players,
				     const item::ItemRegistry &items,
				     World &world)
	: players_(players)
	, items_(items)
	, world_(world)
{
}

Inventory *DecorationService::restore(const core::MapId map_id,
				      const math::Coordinate &position,
				      const core::ItemId &type)
{
	Map *map = world_.find_map(map_id);
	if (map == nullptr) {
		return nullptr;
	}
	std::unique_ptr<Placeable> placeable = make_placeable(
		world_.next_placeable_id(), type,
		MapPosition{ .map_id = map_id, .coordinate = position });

	// Se guarda el puntero al cofre antes de mover el placeable al mapa.
	auto *chest = dynamic_cast<Chest *>(placeable.get());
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
	const Player *player = players_.find(player_id);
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
	Player *player = players_.find(player_id);
	if (player == nullptr) {
		return failure(PlacementStatus::PlayerNotFound);
	}

	PlacementStatus status{};
	if (resolve_source(*player, slot, status) == nullptr) {
		return failure(status);
	}

	Map *map = world_.find_map(player->get_position().map_id);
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

	const MapPosition position{ .map_id = map->get_id(),
				    .coordinate = target };
	return commit_placement(*player, *map, slot,
				player->get_inventory().at(slot).id, position);
}

const Item *DecorationService::resolve_source(const Player &player,
					      const std::size_t slot,
					      PlacementStatus &status) const
{
	const Inventory &inventory = player.get_inventory();
	if (slot >= inventory.capacity() || inventory.at(slot).empty()) {
		status = PlacementStatus::EmptySlot;
		return nullptr;
	}

	const Item *definition = items_.find(inventory.at(slot).id);
	if (definition->category != ItemCategory::Decoration) {
		status = PlacementStatus::NotDecoration;
		return nullptr;
	}
	return definition;
}

PlacementResult DecorationService::commit_placement(
	Player &player, Map &map, const std::size_t slot,
	const core::ItemId item_id, const MapPosition &position) const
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

PickupStatus
DecorationService::validate_pickup(const Player &player,
				   const math::Coordinate &target, Map *&map,
				   const Placeable *&placed) const noexcept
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

bool DecorationService::stage_pickup_items(Inventory &inventory,
					   const core::ItemId &item_id,
					   const Placeable &placed) const
{
	const auto *chest = dynamic_cast<const Chest *>(&placed);
	const std::vector<InventorySlot> snapshot = take_snapshot(inventory);
	const bool was_changed = inventory.has_changed();

	// Se prueba la operación completa y se revierte si algo no cabe: ni el
	// objeto ni su contenido se pierden.
	bool fits = chest == nullptr || add_chest_contents(inventory, *chest);
	if (fits) {
		const Item *definition = items_.find(item_id);
		fits = inventory.add({ .id = item_id, .quantity = 1 },
				     stack_limit(definition)) == 0;
	}
	if (!fits) {
		restore_snapshot(inventory, snapshot, was_changed);
	}
	return fits;
}

bool DecorationService::commit_pickup(Map &map, const Placeable &placed,
				      const math::Coordinate &target,
				      PickupResult &result) const noexcept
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
	result.position = MapPosition{
		.map_id = map.get_id(),
		.coordinate = target,
	};
	return true;
}

PickupResult DecorationService::pick_up(const core::PlayerId player_id,
					const math::Coordinate &target)
{
	Player *player = players_.find(player_id);
	if (player == nullptr) {
		return pickup_failure(PickupStatus::PlayerNotFound);
	}

	Map *map = nullptr;
	const Placeable *placed = nullptr;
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
	for (const Player *other : players_.all()) {
		if (other != nullptr &&
		    other->get_position().map_id == map_id &&
		    TileUnits::overlaps(other->get_units(), target_units)) {
			return true;
		}
	}
	return false;
}

bool DecorationService::is_decoration_map(const MapType type) noexcept
{
	return type == MapType::Farm || type == MapType::HomeInterior;
}

std::uint16_t DecorationService::stack_limit(const Item *definition) noexcept
{
	if (definition != nullptr) {
		return definition->max_stack;
	}
	return MAX_STACK_SIZE;
}

std::unique_ptr<Placeable>
DecorationService::make_placeable(const core::PlaceableId id,
				  const core::ItemId &item_id,
				  const MapPosition &position)
{
	if (item_id == CHEST_ITEM_ID) {
		return std::make_unique<Chest>(id, position);
	}
	return std::make_unique<Placeable>(id, item_id, position);
}

MapCell
DecorationService::decoration_cell(const math::Coordinate &position) noexcept
{
	return MapCell{
		.position = position,
		.properties = TileProperties{ .walkable = false },
	};
}

std::vector<InventorySlot>
DecorationService::take_snapshot(const Inventory &inventory)
{
	std::vector<InventorySlot> snapshot;
	snapshot.reserve(inventory.capacity());
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		snapshot.push_back(inventory.at(slot));
	}
	return snapshot;
}

void DecorationService::restore_snapshot(
	Inventory &inventory, const std::vector<InventorySlot> &snapshot,
	const bool was_changed) noexcept
{
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		inventory.at(slot) = snapshot[slot];
	}
	inventory.set_changed(was_changed);
}

bool DecorationService::add_chest_contents(Inventory &inventory,
					   const Chest &chest)
{
	const auto &contents = chest.get_inventory();
	for (std::size_t slot = 0; slot < contents.capacity(); ++slot) {
		const InventorySlot &source = contents.at(slot);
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
