#include "match_restorer.h"

#include <unordered_map>

namespace infrastructure::persistence
{

MatchRestorer::MatchRestorer(
	application::player::PlayerManager &players,
	std::unordered_map<core::PlayerId, std::string> &usernames,
	application::farming::FarmService &farm,
	application::decoration::DecorationService &decorations,
	application::animal::AnimalService &animals,
	application::community::CommunityCenterService &community)
	: players_(players)
	, usernames_(usernames)
	, farm_(farm)
	, decorations_(decorations)
	, animals_(animals)
	, community_(community)
{
}

void MatchRestorer::restore_player(const SavedPlayer &saved)
{
	// No hay forma de crear un jugador desconectado: add() lo crea
	// (asignándole cabaña, cama y spawn) y remove() lo pasa a
	// desconectados hasta que retome la partida.
	usernames_[saved.id] = saved.username;
	domain::player::Player &player =
		players_.add(saved.id, saved.character);
	player.set_gold(saved.gold);
	player.set_vitals(saved.vitals);
	domain::inventory::Inventory &inventory = player.get_inventory();
	restore_inventory(inventory, saved.inventory);
	players_.remove(saved.id);
}

void MatchRestorer::restore_world(const SavedMatch &saved)
{
	restore_tiles(saved.tiles);
	restore_decorations(saved.decorations);
	restore_animals(saved.animals);
	restore_community(saved.community_sets);
}

void MatchRestorer::restore_tiles(const std::vector<SavedTile> &tiles)
{
	for (const persistence::SavedTile &tile : tiles) {
		farm_.restore_tilled(tile.map, tile.position);
		if (tile.crop.has_value()) {
			farm_.restore_crop(tile.map, tile.position,
					   tile.crop->id, tile.crop->state);
		}
	}
}

void MatchRestorer::restore_decorations(
	const std::vector<SavedDecoration> &decorations)
{
	for (const persistence::SavedDecoration &decoration : decorations) {
		domain::inventory::Inventory *inventory = decorations_.restore(
			decoration.map, decoration.position, decoration.type);
		if (inventory != nullptr) {
			restore_inventory(*inventory, decoration.inventory);
		}
	}
}

void MatchRestorer::restore_animals(const std::vector<SavedAnimal> &animals)
{
	for (const persistence::SavedAnimal &animal : animals) {
		animals_.restore(animal.species, animal.state);
	}
}

void MatchRestorer::restore_community(const std::vector<SavedSet> &sets)
{
	for (const persistence::SavedSet &set : sets) {
		community_.restore(set.id, set.progress);
	}
}

void MatchRestorer::restore_inventory(domain::inventory::Inventory &inventory,
				      const std::vector<SavedSlot> &slots)
{
	inventory.clear();
	for (const persistence::SavedSlot &slot : slots) {
		if (slot.slot < inventory.capacity()) {
			inventory.at(slot.slot) = slot.content;
		}
	}
}

} // namespace infrastructure::persistence
