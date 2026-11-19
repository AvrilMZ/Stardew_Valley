//
// Created by avril on 13/10/26.
//
#include "player_manager.h"

#include <stdexcept>
#include <vector>

namespace application::player
{
PlayerManager::PlayerManager(domain::world::World &world,
			     PlayerInitializer &initializer)
	: world_(world)
	, initializer_(initializer)
{
}

domain::player::Player &
PlayerManager::add(const core::PlayerId id,
		   const Customization::Character &character)
{
	const bool exists_connected = world_.find_player(id) != nullptr;
	const bool exists_disconnected = world_.find_disconnected_player(id) !=
					 nullptr;
	domain::player::Player *player = world_.add_player(id, character);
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

domain::player::Player *PlayerManager::find(const core::PlayerId id)
{
	return world_.find_player(id);
}

std::vector<domain::player::Player *> PlayerManager::all()
{
	return world_.all_connected_players();
}
} // namespace application::player
