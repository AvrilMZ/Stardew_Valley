#include "player_state_builder.h"

#include <memory>
#include <utility>
#include <vector>

#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/dto/map_player_location_dto.h"
#include "common/protocol/server/message/dto/player_character_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"
#include "server/domain/inventory/inventory_slot.h"

namespace infrastructure::game
{

PlayerStateBuilder::PlayerStateBuilder(
	application::player::PlayerManager &players)
	: players_(players)
{
}

std::shared_ptr<PlayerStateBuilder::PlayerInventory>
PlayerStateBuilder::inventory_of(const domain::player::Player &player) const
{
	using Inventory = domain::inventory::Inventory;
	using InventorySlot = domain::inventory::InventorySlot;
	using ItemSlot = Protocol::Server::Message::DTO::ItemSlot;

	const Inventory &player_inv = player.get_inventory();
	std::vector<ItemSlot> inventory;
	inventory.reserve(player_inv.capacity());
	for (size_t i = 0; i < player_inv.capacity(); i++) {
		const InventorySlot &slot = player_inv.at(i);
		inventory.push_back(ItemSlot{ slot.id.value(), slot.quantity,
					      slot.quality });
	}
	return std::make_shared<PlayerInventory>(
		static_cast<uint8_t>(player.get_selected_slot()), inventory);
}

std::shared_ptr<PlayerStateBuilder::PlayerStats>
PlayerStateBuilder::stats_of(const domain::player::Player &player) const
{
	using Stats = Protocol::Server::Message::DTO::Stats;

	Stats stats{
		static_cast<uint32_t>(player.get_gold()),
		static_cast<uint32_t>(player.get_health()),
		static_cast<uint32_t>(player.get_max_health()),
		static_cast<uint32_t>(player.get_energy()),
		static_cast<uint32_t>(player.get_max_energy()),
	};
	return std::make_shared<PlayerStats>(stats);
}

std::shared_ptr<PlayerStateBuilder::Characters>
PlayerStateBuilder::characters() const
{
	using PlayerCharacter = Protocol::Server::Message::DTO::PlayerCharacter;

	const std::vector<domain::player::Player *> all_players =
		players_.all();
	std::vector<PlayerCharacter> characters;
	characters.reserve(all_players.size());
	for (const domain::player::Player *player : all_players) {
		// cppcheck-suppress useStlAlgorithm
		characters.push_back(PlayerCharacter{
			player->get_id().value(), player->get_character() });
	}
	return std::make_shared<Characters>(characters);
}

std::shared_ptr<PlayerStateBuilder::PlayerLocations>
PlayerStateBuilder::locations() const
{
	using PlayerLocation = Protocol::Server::Message::DTO::PlayerLocation;

	const std::vector<domain::player::Player *> all_players =
		players_.all();
	std::vector<PlayerLocation> locations;
	locations.reserve(all_players.size());
	for (const domain::player::Player *player : all_players) {
		// cppcheck-suppress useStlAlgorithm
		locations.push_back(
			PlayerLocation{ player->get_id().value(),
					player->get_position().map_id.value(),
					player->get_units() });
	}
	return std::make_shared<PlayerLocations>(std::move(locations));
}

} // namespace infrastructure::game
