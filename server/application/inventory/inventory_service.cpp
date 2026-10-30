//
// Created by avril on 28/10/26.
//

#include "inventory_service.h"

namespace application::inventory
{
InventoryService::InventoryService(ports::IPlayerManager &players,
				   const item::ItemRegistry &items,
				   const int action_energy_cost)
	: players_(players)
	, items_(items)
	, action_energy_cost_(action_energy_cost)
{
}

std::uint16_t InventoryService::add_item(const core::PlayerId player_id,
					 const core::ItemId &item_id,
					 const std::uint16_t quantity)
{
	if (quantity == 0) {
		return 0;
	}

	auto *player = find_player(player_id);
	if (player == nullptr) {
		return quantity;
	}

	const auto *definition = items_.find(item_id);
	if (definition == nullptr) {
		return quantity;
	}

	return player->get_inventory().add({ item_id, quantity },
					   definition->max_stack);
}

std::uint16_t InventoryService::remove_item(const core::PlayerId player_id,
					    const std::size_t slot,
					    const std::uint16_t quantity)
{
	auto *player = find_player(player_id);
	if (player == nullptr) {
		return 0;
	}

	auto &inventory = player->get_inventory();
	if (slot >= inventory.capacity() || quantity == 0) {
		return 0;
	}

	const auto &source = inventory.at(slot);
	if (source.empty()) {
		return 0;
	}

	const auto *definition = items_.find(source.id);
	if (definition != nullptr && !definition->is_discardable()) {
		return 0;
	}

	return inventory.remove(slot, quantity);
}

bool InventoryService::move_item(const core::PlayerId player_id,
				 const std::size_t from, const std::size_t to)
{
	auto *player = find_player(player_id);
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
	auto *player = find_player(player_id);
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
	auto *player = find_player(player_id);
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
	auto *player = find_player(player_id);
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
	auto *player = find_player(player_id);
	if (player == nullptr) {
		return 0;
	}

	return transfer_between(container.get_inventory(), container_slot,
				player->get_inventory(), quantity);
}

bool InventoryService::select_slot(const core::PlayerId player_id,
				   const std::size_t slot)
{
	auto *player = find_player(player_id);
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
	auto *player = find_player(player_id);
	if (player == nullptr) {
		return std::nullopt;
	}

	auto &inventory = player->get_inventory();
	if (slot >= inventory.capacity() || quantity == 0) {
		return std::nullopt;
	}

	const auto &source = inventory.at(slot);
	if (source.empty()) {
		return std::nullopt;
	}

	const auto *definition = items_.find(source.id);
	if (definition != nullptr && !definition->is_discardable()) {
		return std::nullopt;
	}

	const auto item_id = source.id;
	const auto removed = inventory.remove(slot, quantity);
	if (removed == 0) {
		return std::nullopt;
	}

	return domain::item::ItemStack{ item_id, removed };
}

std::uint16_t InventoryService::transfer_item(const core::PlayerId from,
					      const core::PlayerId to,
					      const std::size_t slot,
					      const std::uint16_t quantity)
{
	if (quantity == 0 || from == to) {
		return 0;
	}

	auto *source_player = find_player(from);
	auto *target_player = find_player(to);
	if (source_player == nullptr || target_player == nullptr) {
		return 0;
	}

	return transfer_between(source_player->get_inventory(), slot,
				target_player->get_inventory(), quantity);
}

UseItemResult InventoryService::use_selected(const core::PlayerId player_id)
{
	UseItemResult result;
	auto *player = find_player(player_id);
	if (player == nullptr) {
		return result;
	}

	const auto *selected = player->get_selected_item();
	if (selected == nullptr) {
		return result;
	}

	const auto *definition = items_.find(selected->id);
	if (definition == nullptr || !definition->usable) {
		return result;
	}

	// Usar un item consume energía.
	if (!player->perform_action(action_energy_cost_)) {
		return result;
	}

	result.used = true;
	result.item_id = selected->id;
	const auto quantity_before = selected->quantity;
	result.remaining = quantity_before;

	if (definition->consumable && definition->is_discardable()) {
		const auto consumed = player->get_inventory().remove(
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

	const auto &source_slot = source.at(from);
	if (source_slot.empty()) {
		return 0;
	}

	const auto item_id = source_slot.id;
	const auto max_stack = source_slot.max_stack;
	const auto removed = source.remove(from, quantity);
	if (removed == 0) {
		return 0;
	}

	const auto remaining = destination.add({ item_id, removed }, max_stack);
	if (remaining > 0) {
		// Devolver el remanente al origen para no perder items.
		(void)source.add({ item_id, remaining }, max_stack);
	}

	return static_cast<std::uint16_t>(removed - remaining);
}

domain::player::Player *
InventoryService::find_player(const core::PlayerId id) const
{
	return players_.find(id);
}
} // namespace application::inventory
