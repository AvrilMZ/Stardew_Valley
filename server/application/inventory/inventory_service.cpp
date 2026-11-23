//
// Created by avril on 28/10/26.
//

#include "inventory_service.h"

namespace application::inventory
{
InventoryService::InventoryService(player::PlayerManager &players,
				   const item::ItemRegistry &items,
				   const int action_energy_cost)
	: players_(players)
	, items_(items)
	, action_energy_cost_(action_energy_cost)
{
}

std::uint16_t InventoryService::add_item(const core::PlayerId player_id,
					 const core::ItemId &item_id,
					 const std::uint16_t quantity,
					 const Quality quality)
{
	if (quantity == 0) {
		return 0;
	}

	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return quantity;
	}

	const domain::item::Item *definition = items_.find(item_id);
	if (definition == nullptr) {
		return quantity;
	}

	return player->get_inventory().add({ item_id, quantity, quality },
					   definition->max_stack);
}

std::uint16_t InventoryService::remove_item(const core::PlayerId player_id,
					    const std::size_t slot,
					    const std::uint16_t quantity)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return 0;
	}

	domain::inventory::Inventory &inventory = player->get_inventory();
	if (slot >= inventory.capacity() || quantity == 0) {
		return 0;
	}

	const domain::inventory::InventorySlot &source = inventory.at(slot);
	if (source.empty()) {
		return 0;
	}

	const domain::item::Item *definition = items_.find(source.id);
	if (definition != nullptr && !definition->is_discardable()) {
		return 0;
	}

	return inventory.remove(slot, quantity);
}

bool InventoryService::move_item(const core::PlayerId player_id,
				 const std::size_t from, const std::size_t to)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return false;
	}

	return player->get_inventory().move(from, to);
}

bool InventoryService::move_to_container(
	const core::PlayerId player_id, const std::size_t player_slot,
	domain::capabilities::IContainer &container,
	const std::size_t container_slot)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return false;
	}

	return player->get_inventory().move_to(container.get_inventory(),
					       player_slot, container_slot);
}

bool InventoryService::move_from_container(
	const core::PlayerId player_id,
	domain::capabilities::IContainer &container,
	const std::size_t container_slot, const std::size_t player_slot)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return false;
	}

	return container.get_inventory().move_to(player->get_inventory(),
						 container_slot, player_slot);
}

std::uint16_t
InventoryService::store_item(const core::PlayerId player_id,
			     const std::size_t player_slot,
			     domain::capabilities::IContainer &container,
			     const std::uint16_t quantity)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return 0;
	}

	return transfer_between(player->get_inventory(), player_slot,
				container.get_inventory(), quantity);
}

std::uint16_t
InventoryService::take_item(const core::PlayerId player_id,
			    domain::capabilities::IContainer &container,
			    const std::size_t container_slot,
			    const std::uint16_t quantity)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return 0;
	}

	return transfer_between(container.get_inventory(), container_slot,
				player->get_inventory(), quantity);
}

bool InventoryService::select_slot(const core::PlayerId player_id,
				   const std::size_t slot)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return false;
	}

	return player->select_slot(slot);
}

std::optional<domain::item::ItemStack>
InventoryService::drop_item(const core::PlayerId player_id,
			    const std::size_t slot,
			    const std::uint16_t quantity)
{
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return std::nullopt;
	}

	domain::inventory::Inventory &inventory = player->get_inventory();
	if (slot >= inventory.capacity() || quantity == 0) {
		return std::nullopt;
	}

	const domain::inventory::InventorySlot &source = inventory.at(slot);
	if (source.empty()) {
		return std::nullopt;
	}

	const domain::item::Item *definition = items_.find(source.id);
	if (definition != nullptr && !definition->is_discardable()) {
		return std::nullopt;
	}

	const core::ItemId item_id = source.id;
	const Quality quality = source.quality;
	const std::uint16_t removed = inventory.remove(slot, quantity);
	if (removed == 0) {
		return std::nullopt;
	}

	return domain::item::ItemStack{ item_id, removed, quality };
}

bool InventoryService::is_giftable(const core::ItemId &item_id) const
{
	const domain::item::Item *definition = items_.find(item_id);
	if (definition == nullptr) {
		return false;
	}
	return definition->is_giftable();
}

std::uint16_t InventoryService::transfer_item(const core::PlayerId from,
					      const core::PlayerId to,
					      const std::size_t slot,
					      const std::uint16_t quantity)
{
	if (quantity == 0 || from == to) {
		return 0;
	}

	domain::player::Player *source_player = find_player(from);
	domain::player::Player *target_player = find_player(to);
	if (source_player == nullptr || target_player == nullptr) {
		return 0;
	}

	domain::inventory::Inventory &source_inventory =
		source_player->get_inventory();
	if (slot >= source_inventory.capacity()) {
		return 0;
	}

	const domain::inventory::InventorySlot &source_slot =
		source_inventory.at(slot);
	if (source_slot.empty()) {
		return 0;
	}

	const domain::item::Item *definition = items_.find(source_slot.id);
	if (definition != nullptr && !definition->is_giftable()) {
		return 0;
	}

	return transfer_between(source_inventory, slot,
				target_player->get_inventory(), quantity);
}

UseItemResult InventoryService::use_selected(const core::PlayerId player_id)
{
	UseItemResult result;
	domain::player::Player *player = find_player(player_id);
	if (player == nullptr) {
		return result;
	}

	const domain::inventory::InventorySlot *selected =
		player->get_selected_item();
	if (selected == nullptr) {
		return result;
	}

	const domain::item::Item *definition = items_.find(selected->id);
	if (definition == nullptr || !definition->usable) {
		return result;
	}

	// Usar un item consume energía.
	if (!player->perform_action(action_energy_cost_)) {
		return result;
	}

	result.used = true;
	result.item_id = selected->id;
	const std::uint16_t quantity_before = selected->quantity;
	result.remaining = quantity_before;

	if (definition->consumable && definition->is_discardable()) {
		const std::uint16_t consumed = player->get_inventory().remove(
			player->get_selected_slot(), 1);
		result.consumed = consumed == 1;
		result.remaining =
			static_cast<std::uint16_t>(quantity_before - consumed);
	}

	return result;
}

std::uint16_t InventoryService::transfer_between(
	domain::inventory::Inventory &source, const std::size_t from,
	domain::inventory::Inventory &destination, const std::uint16_t quantity)
{
	if (quantity == 0 || &source == &destination ||
	    from >= source.capacity()) {
		return 0;
	}

	const domain::inventory::InventorySlot &source_slot =
		source.at(from);
	if (source_slot.empty()) {
		return 0;
	}

	const core::ItemId item_id = source_slot.id;
	const Quality quality = source_slot.quality;
	const std::uint16_t max_stack = source_slot.max_stack;
	const std::uint16_t removed = source.remove(from, quantity);
	if (removed == 0) {
		return 0;
	}

	const std::uint16_t remaining =
		destination.add({ item_id, removed, quality }, max_stack);
	if (remaining > 0) {
		// Devolver el remanente al origen para no perder items.
		(void)source.add({ item_id, remaining, quality }, max_stack);
	}

	return static_cast<std::uint16_t>(removed - remaining);
}

domain::player::Player *
InventoryService::find_player(const core::PlayerId id) const
{
	return players_.find(id);
}
} // namespace application::inventory
