#ifndef STARDEW_VALLEY_PLAYER_STATE_BUILDER_H
#define STARDEW_VALLEY_PLAYER_STATE_BUILDER_H

#include <memory>

#include "common/protocol/server/message/msg_characters.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_locations.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "server/application/player/player_manager.h"

namespace infrastructure::game
{

class PlayerStateBuilder {
    private:
	application::player::PlayerManager &players_;

    public:
	using Characters = Protocol::Server::Message::Characters;
	using PlayerInventory = Protocol::Server::Message::PlayerInventory;
	using PlayerStats = Protocol::Server::Message::PlayerStats;
	using PlayerLocations = Protocol::Server::Message::PlayerLocations;

	explicit PlayerStateBuilder(application::player::PlayerManager &players);

	/**
	 * @brief Crea un mensaje PlayerInventory con todos los slots del
	 * inventario del jugador y el slot seleccionado.
	 */
	std::shared_ptr<PlayerInventory>
	inventory_of(const domain::player::Player &player) const;

	/**
	 * @brief Crea un mensaje PlayerStats con el oro, la vida y la energía
	 * del jugador.
	 */
	std::shared_ptr<PlayerStats>
	stats_of(const domain::player::Player &player) const;

	/**
	 * @brief Crea un mensaje Characters con el ID y la customización de
	 * todos los jugadores de la partida.
	 */
	std::shared_ptr<Characters> characters() const;

	/**
	 * @brief Arma un mensaje con la posición de cada jugador de la partida,
	 * sin importar el mapa (para el mapa general).
	 */
	std::shared_ptr<PlayerLocations> locations() const;
};

} // namespace infrastructure::game

#endif // STARDEW_VALLEY_PLAYER_STATE_BUILDER_H
