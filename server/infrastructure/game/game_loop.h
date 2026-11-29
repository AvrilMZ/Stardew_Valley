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
#include "server/infrastructure/persistence/match_restorer.h"
#include "server/infrastructure/game/state/game_state_publisher.h"

namespace infrastructure::game
{
class GameLoop : public Thread {
    private:
	using Player = domain::player::Player;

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
	persistence::MatchRestorer restorer_;
	GameStatePublisher publisher_;
	CommandHandler command_handler_;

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
