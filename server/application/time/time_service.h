//
// Created by avril on 29/10/26.
//

#ifndef STARDEW_VALLEY_TIME_SERVICE_H
#define STARDEW_VALLEY_TIME_SERVICE_H

#include "server/domain/time/game_clock.h"
#include "server/application/time/time_events.h"

namespace application::time
{
class TimeService {
    public:
	TimeService(domain::time::GameClock clock, TimeEvents &events);

	/**
	 * @brief Actualiza el reloj, publica los cambios detectados e inicia
	 * automáticamente el día siguiente al llegar a las 2:00.
	 *
	 * @param real_dt Tiempo real transcurrido desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> real_dt);

	/**
	 * @brief Avanza al día siguiente y publica el cambio de día.
	 */
	void sleep_until_next_day();

	/**
	 * @brief Pausa el avance del reloj.
	 */
	void pause() noexcept;

	/**
	 * @brief Reanuda el avance del reloj.
	 */
	void resume() noexcept;

	/**
	 * @brief Indica si el servicio está pausado.
	 *
	 * @return `true` si está pausado; de lo contrario, `false`.
	 */
	[[nodiscard]] bool is_paused() const noexcept;

	/**
	 * @brief Cambia la velocidad del reloj.
	 *
	 * @param game_minutes_per_real_second Minutos de juego por segundo real.
	 */
	void set_speed(double game_minutes_per_real_second) noexcept;

	/**
	 * @brief Consulta el tiempo actual del juego.
	 *
	 * @return Día, hora y minuto actuales.
	 */
	[[nodiscard]] domain::time::GameTime now() const noexcept;

	TimeService(const TimeService &) = delete;
	TimeService &operator=(const TimeService &) = delete;

    private:
	domain::time::GameClock clock_;
	TimeEvents &events_;
	bool paused_{ false };
};
} // namespace application::time

#endif //STARDEW_VALLEY_TIME_SERVICE_H
