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

#include "common/constant_rate_loop.h"
#include "common/queue.h"
#include "common/thread.h"
#include "server/application/client_request.h"
#include "server/application/player/player_manager.h"
#include "server/application/time/time_events.h"
#include "server/core/types.h"
#include "server/domain/player/player.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/game_handlers.h"
#include "server/infrastructure/game/game_services.h"
#include "server/infrastructure/game/state/game_state_publisher.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/persistence/match_restorer.h"
#include "server/infrastructure/persistence/match_storage.h"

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
	GameServices services_;
	GameHandlers handlers_;
	persistence::MatchRestorer restorer_;
	GameStatePublisher publisher_;

	/**
	 * @brief Consume y despacha todas las solicitudes pendientes de clientes.
	 */
	void process_requests();

	/**
	 * @brief Agrega al jugador que se conecta a la partida y le envía el
	 * estado inicial.
	 */
	void on_player_connected(const application::ClientRequest &request);

	/**
	 * @brief Saca de la partida al jugador que se desconecta, cancela sus
	 * ofertas de comercio y avisa al resto.
	 */
	void on_player_disconnected(const application::ClientRequest &request);

	/**
	 * @brief Avanza al día siguiente los servicios que dependen del día,
	 * avisa por chat lo que hay para hacer en la granja y guarda la partida.
	 */
	void on_day_changed(const application::time::DayChanged &event);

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
