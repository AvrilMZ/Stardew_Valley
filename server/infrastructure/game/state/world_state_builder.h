#ifndef STARDEW_VALLEY_WORLD_STATE_BUILDER_H
#define STARDEW_VALLEY_WORLD_STATE_BUILDER_H

#include <vector>

#include "common/protocol/server/message/dto/animal_state_dto.h"
#include "common/protocol/server/message/dto/enemy_state_dto.h"
#include "common/protocol/server/message/dto/mineral_tile_dto.h"
#include "common/protocol/server/message/dto/tilled_tile_dto.h"
#include "common/protocol/server/message/dto/trap_state_dto.h"
#include "server/domain/world/map/map.h"
#include "server/application/animal/animal_service.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/dungeon/trap_service.h"

namespace infrastructure::game
{

class WorldStateBuilder {
    private:
	const application::dungeon::TrapService &traps_;
	const application::enemy::EnemyService &enemies_;
	const application::animal::AnimalService &animals_;

    public:
	using AnimalState = Protocol::Server::Message::DTO::AnimalState;
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;
	using MineralTile = Protocol::Server::Message::DTO::MineralTile;
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;
	using TrapState = Protocol::Server::Message::DTO::TrapState;

	WorldStateBuilder(const application::dungeon::TrapService &traps,
			  const application::enemy::EnemyService &enemies,
			  const application::animal::AnimalService &animals);

	/**
	 * @brief Obtiene los tiles labrados (con o sin cultivo) del mapa recibido
	 * y construye, por cada tile, un DTO TilledTile.
	 * 
	 * @return Vector de DTOs TilledTile para enviar por snapshot.
	 */
	std::vector<TilledTile>
	tilled_tiles_of(const domain::world::Map &map) const;

	/**
	 * @brief Obtiene las piedras con mineral del mapa para el snapshot y construye,
	 * por cada tile, un DTO Mineral Tile.
	 * 
	 * @return Vector de DTOs MineralTile para enviar por snapshot.
	 */
	std::vector<MineralTile>
	mineral_tiles_of(const domain::world::Map &map) const;

	/**
	 * @brief Obtiene las trampas del mapa y construye, por cada una de ellas,
	 * un DTO TrapState.
	 * 
	 * @return Vector de DTOs TrapState para enviar por snapshot.
	 */
	std::vector<TrapState> traps_of(const domain::world::Map &map) const;

	/**
	 * @brief Obtiene los enemigos del mapa y construye, por cada uno de ellos,
	 * un DTO EnemyState.
	 * 
	 * @return Vector de DTOs EnemyState para enviar por snapshot.
	 */
	std::vector<EnemyState> enemies_of(const domain::world::Map &map) const;

	/**
	 * @brief Obtiene los animales del mapa y construye, por cada uno de ellos,
	 * un DTO AnimalState.
	 * 
	 * @return Vector de DTOs AnimalState para enviar por snapshot.
	 */
	std::vector<AnimalState>
	animals_of(const domain::world::Map &map) const;
};

} // namespace infrastructure::game

#endif // STARDEW_VALLEY_WORLD_STATE_BUILDER_H
