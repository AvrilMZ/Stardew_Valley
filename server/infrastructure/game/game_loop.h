//
// Created by avril on 15/10/26.
//

#ifndef STARDEW_VALLEY_GAME_LOOP_H
#define STARDEW_VALLEY_GAME_LOOP_H

#include <chrono>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/queue.h"
#include "common/thread.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/message/dto/animal_state_dto.h"
#include "common/protocol/server/message/dto/dungeon_chest_state_dto.h"
#include "common/protocol/server/message/dto/enemy_state_dto.h"
#include "common/protocol/server/message/dto/mineral_tile_dto.h"
#include "common/protocol/server/message/dto/tilled_tile_dto.h"
#include "common/protocol/server/message/dto/trap_state_dto.h"
#include "server/core/types.h"
#include "server/domain/config/game_data.h"
#include "server/domain/player/player.h"
#include "server/domain/world/world.h"
#include "server/application/client_request.h"
#include "server/application/animal/animal_registry.h"
#include "server/application/animal/animal_service.h"
#include "server/application/community/community_center_service.h"
#include "server/application/day/day_service.h"
#include "server/application/decoration/decoration_service.h"
#include "server/application/decoration/common_chest_service.h"
#include "server/infrastructure/game/command_handlers/container_handlers.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/dungeon/dungeon_service.h"
#include "server/application/dungeon/trap_service.h"
#include "server/application/farming/farm_service.h"
#include "server/application/enemy/combat_service.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/market/market_service.h"
#include "server/application/mining/mining_service.h"
#include "server/application/player/player_manager.h"
#include "server/application/time/time_service.h"
#include "server/application/time/time_events.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/game/command_handlers/interaction_handlers.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/persistence/match_storage.h"

namespace infrastructure::game
{
class GameLoop : public Thread {
    private:
	using Player = domain::player::Player;
	using MineralTile = Protocol::Server::Message::DTO::MineralTile;
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;
	using TrapState = Protocol::Server::Message::DTO::TrapState;
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;
	using AnimalState = Protocol::Server::Message::DTO::AnimalState;
	using DungeonChestState =
		Protocol::Server::Message::DTO::DungeonChestState;

	persistence::MatchStorage storage_;
	const core::MatchId match_id_;
	const std::string match_name_;
	const std::string match_world_;
	net::ClientsMonitor &monitor;
	Queue<application::ClientRequest> match_requests;
	ConstantRateLoop loop_;
	std::chrono::duration<double> frame_time_;
	domain::world::World &world_;
	// Username de todos los jugadores. Utilizado para persistencia.
	std::unordered_map<core::PlayerId, std::string> usernames_;
	application::player::PlayerManager &players_;
	application::inventory::InventoryService inventory_service_;
	application::decoration::DecorationService decoration_service_;
	application::chest::CommonChestService common_chest_service_;
	application::farming::FarmService farm_service_;
	application::animal::AnimalService animal_service_;
	application::mining::MiningService mining_service_;
	application::community::CommunityCenterService community_center_service_;
	application::enemy::EnemyService enemy_service_;
	application::enemy::CombatService combat_service_;
	application::dungeon::DungeonChestService dungeon_chest_service_;
	application::dungeon::DungeonService dungeon_service_;
	application::dungeon::TrapService trap_service_;
	application::market::MarketService market_service_;
	application::time::TimeEvents time_events_;
	application::time::TimeService time_service_;
	application::day::DayService day_service_;
	InteractionHandlers interaction_handlers_;
	ContainerHandlers container_handlers_;
	CommandHandler command_handler_;
	// Relaciona cada jugador con el último mapa cuyo layout recibió.
	// Permite detectar cambios de mapa producidos por portales o por el reinicio del día.
	std::unordered_map<core::PlayerId, core::MapId> sent_maps_;
	// Última versión del layout enviada a cada jugador.
	// Cambia cuando se colocan o eliminan decoraciones.
	std::unordered_map<core::PlayerId, std::uint64_t> sent_map_revisions_;

	/**
	 * @brief Consume y despacha todas las solicitudes pendientes de clientes.
	 */
	void process_requests();

	/**
	 * @brief Carga en el mundo las entidades móviles vigentes para las
	 * colisiones dinámicas de este tick.
	 */
	void refresh_collisions() const;

	/**
	 * @brief Observa la sala de cada jugador para el requisito de
	 * supervivencia del centro comunitario.
	 */
	void observe_community_rooms();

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

	/**
	 * @brief Crea un mensaje MapLayout con toda la información necesaria para el
	 * renderizado del mapa (alto, ancho, tiles, overlays y elementos) y se lo
	 * envía a un nuevo jugador al detectar su conexión.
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

    public:
	GameLoop(const std::string &saves_dir, const core::MatchId &match_id,
		 const std::string &match_name, const std::string &match_world,
		 net::ClientsMonitor &monitor, domain::world::World &world,
		 std::uint32_t initial_day,
		 application::player::PlayerManager &players,
		 const application::item::ItemRegistry &items,
		 const application::farming::CropRegistry &crops,
		 const application::animal::AnimalRegistry &animals,
		 const std::vector<domain::community::CommunitySet>
			 &community_sets,
		 const std::vector<domain::market::Vendor> &vendors,
		 double game_minutes_per_real_second, uint32_t tick_rate,
		 int action_energy_cost,
		 const domain::config::GameConfig &config);

	/**
	 * @brief Ejecuta el bucle del servidor y actualiza mundo y tiempo de juego
	 * siguiendo el ritmo de ticks configurado.
	 */
	void run() override;

	/**
	 * @brief Inicializa un Player a partir de los datos persistidos en disco
	 * y lo agrega al map `usernames_` y a la lista de desconectados.
	 * 
	 * Sólo se llama al restaurar una partida guardada, antes de iniciar el loop,
	 * por lo que no requiere mutex.
	 */
	void restore_player(const persistence::SavedPlayer &saved);

	/**
	 * @brief Restaura los tiles labrados de una partida guardada y, si
	 * tienen, sus cultivos.
	 *
	 * Debe llamarse antes de iniciar el loop.
	 */
	void restore_tiles(const std::vector<persistence::SavedTile> &tiles);

	/**
	 * @brief Carga en `inventory` los slots guardados, cada uno en su
	 * posición. Se usa para el inventario de los jugadores y el de los
	 * cofres.
	 */
	void
	restore_inventory(domain::inventory::Inventory &inventory,
			  const std::vector<persistence::SavedSlot> &slots);

	/**
	 * @brief Vuelve a colocar las decoraciones guardadas en sus mapas y, si
	 * son cofres, restaura su contenido.
	 */
	void restore_decorations(
		const std::vector<persistence::SavedDecoration> &decorations);

	/**
	 * @brief Vuelve a agregar a la granja los animales guardados.
	 */
	void
	restore_animals(const std::vector<persistence::SavedAnimal> &animals);

	/**
	 * @brief Restaura el progreso de los sets del centro comunitario.
	 */
	void restore_community(const std::vector<persistence::SavedSet> &sets);

	/**
	 * @brief Restaura el estado del mundo de una partida guardada.
	 */
	void restore_world(const persistence::SavedMatch &saved);

	/**
	 * @brief Devuelve la cola usada para entregar solicitudes al bucle.
	 *
	 * @return Referencia a la cola compartida de solicitudes de clientes.
	 */
	Queue<application::ClientRequest> &get_requests_queue();

	/**
	 * @brief Devuelve los eventos de tiempo para registrar sus handlers.
	 *
	 * @return Referencia a los eventos de tiempo propiedad de este bucle.
	 */
	application::time::TimeEvents &get_time_events() noexcept;

	/**
	 * @brief Devuelve el servicio de mercado del bucle.
	 *
	 * @return Referencia al servicio que resuelve compras y ventas.
	 */
	application::market::MarketService &get_market_service() noexcept;

	/**
	 * @brief Genera los elementos iniciales de las mazmorras.
	 *
	 * @pre Debe llamarse después de cargar el mundo.
	 */
	void spawn_initial_dungeon();

	GameLoop(const GameLoop &) = delete;
	GameLoop &operator=(const GameLoop &) = delete;
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_LOOP_H
