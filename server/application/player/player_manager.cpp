#include "player_manager.h"

#include <stdexcept>
#include <vector>

namespace application::player
{
using domain::player::Player;
using domain::world::World;

PlayerManager::PlayerManager(World &world, PlayerInitializer &initializer)
	: world_(world)
	, initializer_(initializer)
{
}

Player &PlayerManager::add(const core::PlayerId id,
			   const Customization::Character &character)
{
	const bool exists_connected = world_.find_player(id) != nullptr;
	const bool exists_disconnected = world_.find_disconnected_player(id) !=
					 nullptr;
	Player *player = world_.add_player(id, character);
	if (player == nullptr) {
		throw std::runtime_error(
			"No hay una posición de spawn disponible para el jugador");
	}

	if (!exists_connected && !exists_disconnected) {
		initializer_.initialize(*player);
	}
	return *player;
}

void PlayerManager::remove(const core::PlayerId id)
{
	world_.remove_player(id);
}

Player *PlayerManager::find(const core::PlayerId id)
{
	return world_.find_player(id);
}

std::vector<Player *> PlayerManager::all()
{
	return world_.all_connected_players();
}
} // namespace application::player
