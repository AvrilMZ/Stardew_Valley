//
// Created by avril on 13/10/26.
//
#include "player_manager.h"

#include <memory>
#include <stdexcept>

#include "server/domain/decoration/bed.h"
#include "server/domain/world/map.h"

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
		place_starting_bed(*player);
		initializer_.initialize(*player);
	}
	return *player;
}

void PlayerManager::place_starting_bed(domain::player::Player &player)
{
	const domain::world::MapPosition position = player.get_position();
	domain::world::Map *map = world_.find_map(position.map_id);
	if (map == nullptr) {
		throw std::runtime_error(
			"No se encontró el mapa del jugador para colocar la cama");
	}

	if (map->find_bed(player.get_id()) != nullptr) {
		return;
	}

	// FIXME: la posición hay que sacarla del TOML que exporta el editor del mapa.
	const core::PlaceableId bed_id = next_placeable_id_;
	++next_placeable_id_;
	std::unique_ptr<domain::decoration::Bed> bed =
		std::make_unique<domain::decoration::Bed>(
		bed_id, core::ItemId{ "bed" }, position, position.coordinate,
		player.get_id());

	if (!map->add_placeable(std::move(bed)) ||
	    !map->assign_bed(player.get_id(), bed_id)) {
		throw std::runtime_error(
			"No se pudo colocar la cama inicial del jugador");
	}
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
