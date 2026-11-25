//
// Created by avril on 29/10/26.
//

#ifndef STARDEW_VALLEY_DAY_SERVICE_H
#define STARDEW_VALLEY_DAY_SERVICE_H

#include <functional>
#include <unordered_set>
#include <vector>

#include "server/application/player/player_manager.h"
#include "server/application/time/time_events.h"
#include "server/application/time/time_service.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/world/world.h"

namespace application::day
{
/**
 * @brief Coordina el final del día y el descanso de los jugadores.
 *
 * Hay tres formas de terminar el día:
 * - Al llegar a las 2:00 el final es forzado: el reloj no se pausa y los
 *   jugadores que no estén durmiendo se desmayan.
 * - Si un jugador se acuesta antes, comienza una espera de confirmaciones.
 *   El reloj sigue avanzando y el día termina cuando todos los jugadores
 *   conectados están durmiendo o confirmaron que están listos.
 * - Si todos los jugadores están durmiendo o inconscientes (por falta de
 *   energía o vida) antes de las 2:00, el día termina anticipadamente.
 *
 * En cualquier caso, quien durmió despierta con toda su vida y energía; quien
 * no lo hizo despierta con la mitad.
 */
class DayService {
    public:
	using DayEndHandler = std::function<void()>;

	DayService(time::TimeService &time, time::TimeEvents &events,
		   player::PlayerManager &players, domain::world::World &world,
		   const domain::config::GameConfig &config);

	/**
	 * @brief Revisa si el día debe terminar por un fin forzado o porque
	 * todos los jugadores confirmaron.
	 */
	void update();

	/**
	 * @brief Registra la confirmación explícita de un jugador para
	 * comenzar el día siguiente.
	 *
	 * Acostarse ya deja al jugador listo; este método permite confirmar
	 * explícitamente a un jugador que está durmiendo.
	 */
	void request_day_ok(core::PlayerId id);

	/**
	 * @brief Pone al jugador en su cama, lo marca como listo e inicia la
	 * espera de confirmaciones.
	 *
	 * Solo es posible si el jugador está sobre su propia cama.
	 *
	 * Si con este jugador ya están todos los conectados listos, el día
	 * termina inmediatamente. Esto cubre, por ejemplo, el modo single-player.
	 *
	 * @return `true` si el jugador quedó durmiendo.
	 */
	[[nodiscard]] bool sleep(core::PlayerId id);

	/**
	 * @brief Registra una actualización que debe ejecutarse antes de
	 * comenzar el día siguiente (cultivos, animales, etc.).
	 */
	void on_day_end(DayEndHandler handler);

	/**
	 * @return `true` mientras se espera que los jugadores confirmen el
	 * final del día.
	 */
	[[nodiscard]] bool is_waiting_for_day() const noexcept;

	/**
	 * @brief Fuerza el cierre del día actual y avanza al siguiente.
	 *
	 * Pensado para cheats de servidor: procesa el fin de día sin desmayar a
	 * los jugadores (vida y energia al maximo).
	 */
	void skip_to_next_day();

    private:
	/**
	 * @brief Procesa las operaciones correspondientes al cierre del día.
	 *
	 * Si el cierre es forzado, provoca el desmayo de los jugadores que no
	 * se encontraban durmiendo. Luego ejecuta los handlers de fin de día,
	 * devuelve a cada jugador a su cama y lo despierta según haya descansado
	 * o no. Finalmente, reinicia el estado de espera.
	 *
	 * @param forced Indica si el cierre del día es forzado.
	 * @param all_rested Indica si todos los jugadores deben despertar con
	 * vida y energía completas, hayan dormido o no. Lo usa el cheat de
	 * avance de día para no penalizar a quienes no estaban durmiendo.
	 */
	void process_day_end(bool forced, bool all_rested = false);

	/**
	 * @brief Finaliza anticipadamente el día.
	 *
	 * Procesa las operaciones de cierre sin provocar el desmayo de los
	 * jugadores y avanza el reloj hasta el comienzo del día siguiente.
	 */
	void finish_early_day();

	/**
	 * @brief Comprueba si todos los jugadores están listos.
	 *
	 * @return true si todos los jugadores registraron su confirmación o
	 * están inconscientes; false en caso contrario.
	 */
	[[nodiscard]] bool all_players_ready() const;

	/**
	 * @brief Comprueba si todos los jugadores se encuentran inconscientes.
	 *
	 * @return true si todos los jugadores están inconscientes;
	 * false en caso contrario.
	 */
	[[nodiscard]] bool all_players_unconscious() const;

	/**
	 * @brief Actualiza el set de jugadores que ya terminaron su día, agregando
	 * a aquellos que están inconscientes.
	 */
	void mark_unconscious_players_ready();

	time::TimeService &time_;
	player::PlayerManager &players_;
	domain::world::World &world_;
	double interaction_radius_{ 2.5 };
	std::vector<DayEndHandler> day_end_handlers_;
	std::unordered_set<core::PlayerId> ready_players_;
	bool waiting_{ false };
};
} // namespace application::day

#endif // STARDEW_VALLEY_DAY_SERVICE_H
