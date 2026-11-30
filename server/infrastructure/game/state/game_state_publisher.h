#ifndef STARDEW_VALLEY_GAME_STATE_PUBLISHER_H
#define STARDEW_VALLEY_GAME_STATE_PUBLISHER_H

#include <cstdint>
#include <string>
#include <unordered_map>

#include "server/application/animal/animal_service.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/dungeon/trap_service.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/player/player_manager.h"
#include "server/application/time/time_service.h"
#include "server/core/types.h"
#include "server/domain/player/player.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/state/map_layout_builder.h"
#include "server/infrastructure/game/state/player_state_builder.h"
#include "server/infrastructure/game/state/world_state_builder.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{

/**
 * @brief Decide a quién y cuándo mandar cada mensaje de estado del juego.
 *
 * Los mensajes los arman los builders; esta clase sólo los envía y recuerda
 * qué se le mandó a cada jugador. Corre en el hilo del GameLoop, por lo que
 * no necesita lock.
 */
class GameStatePublisher {
    private:
	using Player = domain::player::Player;

	net::ClientsMonitor &monitor_;
	const application::time::TimeService &time_;
	const domain::world::World &world_;
	application::player::PlayerManager &players_;
	application::dungeon::DungeonChestService &dungeon_chests_;

	WorldStateBuilder world_builder_;
	MapLayoutBuilder map_builder_;
	PlayerStateBuilder player_builder_;

	// Relaciona cada jugador con el último mapa cuyo layout recibió.
	// Permite detectar cambios de mapa producidos por portales o por el
	// reinicio del día.
	std::unordered_map<core::PlayerId, core::MapId> sent_maps_;
	// Última versión del layout enviada a cada jugador.
	// Cambia cuando se colocan o eliminan decoraciones.
	std::unordered_map<core::PlayerId, std::uint64_t> sent_map_revisions_;

	/**
	 * @brief Envía al jugador el layout de su mapa y los cofres, y recuerda qué
	 * versión le mandó. 
	 * 
	 * Dado que el mapa es estático y los componentes visuales cambiantes se envían
	 * por snapshot, este mensaje se envía sólo al detectar la conexión.
	 */
	void send_map_to_new_player(const Player &player);

	/**
	 * @brief Envía el layout del mapa a los jugadores que cambiaron de mapa.
	 *
	 * Los portales y el reinicio del día pueden mover a un jugador a otro
	 * mapa. En ese caso el cliente necesita el layout del nuevo mapa.
	 */
	void send_changed_map_layouts();

	/**
	 * @brief Envía el listado de personajes a todos los jugadores (ID y Character
	 * asociado) para que los clientes conozcan la customización de los jugadores.
	 *
	 * Se envía únicamente al detectar una nueva conexión, porque es cuando el nuevo
	 * jugador debe conocer la apariencia de todos los demás jugadores a renderizar,
	 * y el resto debe conocer la del nuevo jugador.
	 */
	void send_characters_to_all_players() const;

	/**
	 * @brief Construye y envía el estado actual del mundo a todos los jugadores.
	 * Se crea un snapshot por mapa. De esta forma, cada jugador conoce únicamente
	 * los datos necesarios para el renderizado, sin recibir datos adicionales que
	 * se sabe de antemano que no serán visibles.
	 * 
	 * El snapshot de un mapa es compartido por todos los jugadores ubicados en él.
	 */
	void send_world_snapshot_to_all_players() const;

	/**
	 * @brief Envía el nuevo estado del inventario a un jugador específico.
	 *
	 * Vuelve a establecer el flag 'changed_' del inventario en false.
	 */
	void send_inventory_update(Player &player);

	/**
	 * @brief Chequea si el inventario de cada jugador fue modificado y envía
	 * el nuevo estado al cliente correspondiente en caso de que haya ocurrido.
	 */
	void send_changed_inventories();

	/**
	 * @brief Envía las estadísticas actualizadas a un jugador específico.
	 *
	 * Vuelve a establecer el flag 'stats_changed_' del jugador en false.
	 */
	void send_player_stats_update(Player &player);

	/**
	 * @brief Chequea si las estadísticas de cada jugador fueron modificadas y
	 * envía las nuevas al cliente correspondiente en caso de que haya ocurrido.
	 */
	void send_changed_stats();

	/**
	 * @brief Envía al jugador los cofres del mapa en el que se encuentra.
	 *
	 * Se llama al entrar a un mapa (junto con el MapLayout) para que el
	 * jugador conozca el estado actual de los cofres, aunque hayan cambiado
	 * antes de que entrara. En mapas sin cofres la lista va vacía.
	 */
	void send_dungeon_chests(const Player &player) const;

	/**
	 * @brief Envía los cofres a los jugadores de cada mapa cuyos cofres
	 * cambiaron (se abrió uno o empezó un día nuevo).
	 */
	void send_changed_dungeon_chests();

	/**
	 * @brief Envía las ubicaciones de todos los jugadores a quienes tienen
	 * abierto el mapa general. El mensaje se arma una sola vez y se comparte
	 * entre todos, como el snapshot.
	 */
	void send_player_locations() const;

    public:
	GameStatePublisher(
		net::ClientsMonitor &monitor,
		const application::time::TimeService &time,
		const domain::world::World &world,
		application::player::PlayerManager &players,
		const application::enemy::EnemyService &enemies,
		const application::animal::AnimalService &animals,
		const application::dungeon::TrapService &traps,
		application::dungeon::DungeonChestService &dungeon_chests);

	/**
	 * @brief Envía al jugador que se conecta un mensaje Welcome, junto con
	 * el layout de su mapa y los cofres. También envía a todos los jugadores
	 * conectados la lista de personajes actualizada con la nueva conexión.
	 */
	void on_player_joined(Player &player);

	/**
	 * @brief Olvida qué mapa y qué versión del layout se le enviaron al
	 * jugador que se desconecta. Hace un broadcast para informar a los
	 * jugadores conectados la desconexión.
	 */
	void on_player_left(core::PlayerId player_id, const std::string &name);

	/**
	 * @brief Envía todo lo que cambió en este tick: layouts, snapshots,
	 * inventarios, estadísticas y cofres de mazmorra.
	 */
	void publish_changes();

	GameStatePublisher(const GameStatePublisher &) = delete;
	GameStatePublisher &operator=(const GameStatePublisher &) = delete;
};

} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_STATE_PUBLISHER_H
