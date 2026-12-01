#include "common_chest_service.h"

#include "server/domain/inventory/inventory.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map/map.h"

namespace application::chest
{
using domain::decoration::Chest;
using domain::decoration::Placeable;
using domain::inventory::Inventory;
using domain::player::Player;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::World;

CommonChestService::CommonChestService(World &world,
				       inventory::InventoryService &inventory,
				       const double interaction_radius)
	: world_(world)
	, inventory_(inventory)
	, interaction_radius_(interaction_radius)
{
}

ChestInteractionResult
CommonChestService::failure(const ChestInteractionStatus status,
			    const bool handled,
			    const core::PlaceableId chest_id) noexcept
{
	ChestInteractionResult result;
	result.status = status;
	result.handled = handled;
	result.placeable_id = chest_id;
	return result;
}

bool CommonChestService::is_near(const MapPosition &from, const MapPosition &to,
				 const double radius) noexcept
{
	if (from.map_id != to.map_id) {
		return false;
	}
	return from.coordinate.distance_to(to.coordinate) <= radius;
}

bool CommonChestService::is_player_near_chest(const core::PlayerId player_id,
					      const Chest &chest) const noexcept
{
	Player *player = world_.find_player(player_id);
	if (player == nullptr) {
		return false;
	}
	return is_near(player->get_position(), chest.get_position(),
		       interaction_radius_);
}

Chest *CommonChestService::find_chest(const core::PlaceableId id) noexcept
{
	for (Map *map : world_.all_maps()) {
		auto *chest = dynamic_cast<Chest *>(map->find_placeable(id));
		if (chest != nullptr) {
			return chest;
		}
	}
	return nullptr;
}

const Chest *
CommonChestService::find_chest(const core::PlaceableId id) const noexcept
{
	for (const Map *map : world_.all_maps()) {
		const auto *chest =
			dynamic_cast<const Chest *>(map->find_placeable(id));
		if (chest != nullptr) {
			return chest;
		}
	}
	return nullptr;
}

Chest *CommonChestService::resolve(const core::PlayerId player_id,
				   const math::Coordinate &target,
				   ChestInteractionStatus &status)
{
	Player *player = world_.find_player(player_id);
	if (player == nullptr) {
		status = ChestInteractionStatus::PlayerNotFound;
		return nullptr;
	}

	Map *map = world_.find_map(player->get_position().map_id);
	if (map == nullptr) {
		status = ChestInteractionStatus::NoChest;
		return nullptr;
	}

	const Placeable *placed = map->placeable_at(target);
	if (placed == nullptr) {
		status = ChestInteractionStatus::NoChest;
		return nullptr;
	}

	Chest *chest = find_chest(placed->get_id());
	if (chest == nullptr) {
		status = ChestInteractionStatus::NoChest;
		return nullptr;
	}

	if (!is_player_near_chest(player_id, *chest)) {
		status = ChestInteractionStatus::TooFar;
		return nullptr;
	}

	status = ChestInteractionStatus::Ok;
	return chest;
}

ChestInteractionResult
CommonChestService::toggle(const core::PlayerId player_id,
			   const math::Coordinate &target)
{
	ChestInteractionStatus status{ ChestInteractionStatus::Ok };
	Chest *chest = resolve(player_id, target, status);
	if (chest == nullptr) {
		bool handled = false;
		if (status == ChestInteractionStatus::TooFar) {
			handled = true;
		}
		return failure(status, handled, core::PlaceableId{});
	}

	ChestInteractionResult result;
	result.handled = true;
	result.placeable_id = chest->get_id();

	const auto it = open_by_player_.find(player_id);
	if (it != open_by_player_.end() && it->second == chest->get_id()) {
		open_by_player_.erase(it);
		result.closed = true;
		return result;
	}

	open_by_player_[player_id] = chest->get_id();
	result.opened = true;
	return result;
}

ChestInteractionResult CommonChestService::close(const core::PlayerId player_id)
{
	const auto it = open_by_player_.find(player_id);
	if (it == open_by_player_.end()) {
		return failure(ChestInteractionStatus::NoOpenChest, false,
			       core::PlaceableId{});
	}

	const core::PlaceableId chest_id = it->second;
	open_by_player_.erase(it);

	ChestInteractionResult result;
	result.status = ChestInteractionStatus::Ok;
	result.handled = true;
	result.closed = true;
	result.placeable_id = chest_id;
	return result;
}

const Chest *
CommonChestService::chest(const core::PlaceableId id) const noexcept
{
	return find_chest(id);
}

Chest *CommonChestService::open_chest_for(const core::PlayerId player_id)
{
	const auto it = open_by_player_.find(player_id);
	if (it == open_by_player_.end()) {
		return nullptr;
	}

	Chest *chest = find_chest(it->second);
	const bool usable = chest != nullptr &&
			    is_player_near_chest(player_id, *chest);
	if (!usable) {
		open_by_player_.erase(it);
		return nullptr;
	}
	return chest;
}

std::optional<core::PlaceableId>
CommonChestService::open_chest(const core::PlayerId player_id) const noexcept
{
	const auto it = open_by_player_.find(player_id);
	if (it == open_by_player_.end()) {
		return std::nullopt;
	}
	return it->second;
}

bool CommonChestService::is_valid_slot(const ChestSide side,
				       const std::size_t slot,
				       const std::size_t player_capacity,
				       const std::size_t chest_capacity) noexcept
{
	if (side == ChestSide::Player) {
		return slot < player_capacity;
	}
	if (side == ChestSide::Container) {
		return slot < chest_capacity;
	}
	return false;
}

core::ItemId CommonChestService::item_at(const Inventory &player_inventory,
					 const Inventory &chest_inventory,
					 const ChestSide side,
					 const std::size_t slot)
{
	if (side == ChestSide::Player) {
		return player_inventory.at(slot).id;
	}
	return chest_inventory.at(slot).id;
}

std::uint16_t CommonChestService::transfer_between_slots(
	Player &player, Chest &chest, const ChestSide from_side,
	const std::size_t from_slot, const ChestSide to_side,
	const std::size_t to_slot, const std::uint16_t quantity)
{
	if (from_side == ChestSide::Player && to_side == ChestSide::Container) {
		if (quantity == 0) {
			const bool changed = inventory_.move_to_container(
				player.get_id(), from_slot, chest, to_slot);
			if (changed) {
				return 1;
			}
			return 0;
		}
		return inventory_.store_item(player.get_id(), from_slot, chest,
					     quantity);
	}

	if (from_side == ChestSide::Container && to_side == ChestSide::Player) {
		if (quantity == 0) {
			const bool changed = inventory_.move_from_container(
				player.get_id(), chest, from_slot, to_slot);
			if (changed) {
				return 1;
			}
			return 0;
		}
		return inventory_.take_item(player.get_id(), chest, from_slot,
					    quantity);
	}

	if (from_side == ChestSide::Player && to_side == ChestSide::Player) {
		const bool changed =
			player.get_inventory().move(from_slot, to_slot);
		if (changed) {
			return 1;
		}
		return 0;
	}

	const bool changed = chest.get_inventory().move(from_slot, to_slot);
	if (changed) {
		return 1;
	}
	return 0;
}

ChestInteractionResult CommonChestService::move(const core::PlayerId player_id,
						const ChestSide from_side,
						const std::size_t from_slot,
						const ChestSide to_side,
						const std::size_t to_slot,
						const std::uint16_t quantity)
{
	Player *player = world_.find_player(player_id);
	if (player == nullptr) {
		return failure(ChestInteractionStatus::PlayerNotFound, false,
			       core::PlaceableId{});
	}

	Chest *chest = open_chest_for(player_id);
	if (chest == nullptr) {
		return failure(ChestInteractionStatus::NoOpenChest, false,
			       core::PlaceableId{});
	}

	const std::size_t player_capacity = player->get_inventory().capacity();
	const std::size_t chest_capacity = chest->get_inventory().capacity();
	if (!is_valid_slot(from_side, from_slot, player_capacity,
			   chest_capacity)) {
		return failure(ChestInteractionStatus::InvalidSlot, true,
			       chest->get_id());
	}
	if (!is_valid_slot(to_side, to_slot, player_capacity, chest_capacity)) {
		return failure(ChestInteractionStatus::InvalidSlot, true,
			       chest->get_id());
	}

	const core::ItemId item_id = item_at(player->get_inventory(),
					     chest->get_inventory(), from_side,
					     from_slot);
	if (item_id.value().empty()) {
		return failure(ChestInteractionStatus::EmptySlot, true,
			       chest->get_id());
	}

	const std::uint16_t moved =
		transfer_between_slots(*player, *chest, from_side, from_slot,
				       to_side, to_slot, quantity);

	ChestInteractionResult result;
	result.status = ChestInteractionStatus::Ok;
	result.handled = true;
	result.moved = moved;
	result.placeable_id = chest->get_id();
	result.item_id = item_id;
	return result;
}

std::vector<std::pair<core::PlayerId, core::PlaceableId> >
CommonChestService::prune_stale()
{
	std::vector<std::pair<core::PlayerId, core::PlaceableId> > closed;
	for (auto it = open_by_player_.begin(); it != open_by_player_.end();) {
		const core::PlaceableId chest_id = it->second;
		Chest *chest = find_chest(chest_id);
		const bool valid = chest != nullptr &&
				   is_player_near_chest(it->first, *chest);
		if (valid) {
			++it;
			continue;
		}

		closed.emplace_back(it->first, chest_id);
		it = open_by_player_.erase(it);
	}
	return closed;
}
} // namespace application::chest
