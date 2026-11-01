//
// Created by avril on 13/10/26.
//
#include "player_manager.h"

#include <stdexcept>

namespace application::player
{
PlayerManager::PlayerManager(domain::world::World &world,
			     PlayerInitializer &initializer)
	: world_(world)
	, initializer_(initializer)
{
}

domain::player::Player &PlayerManager::add(const core::PlayerId id,
					   std::string name)
{
	const bool exists = world_.find_player(id) != nullptr;
	domain::player::Player *player = world_.add_player(id, name);
	if (player == nullptr) {
		throw std::runtime_error(
			"No hay una posición de spawn disponible para el jugador");
	}

	if (!exists) {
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
	return world_.all_players();
}
} // namespace application::player
