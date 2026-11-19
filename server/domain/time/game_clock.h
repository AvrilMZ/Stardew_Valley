//
// Created by avril on 29/10/26.
//

#ifndef STARDEW_VALLEY_GAME_CLOCK_H
#define STARDEW_VALLEY_GAME_CLOCK_H

#include <chrono>
#include "server/domain/time/game_time.h"

namespace domain::time
{
/**
 * @brief Administra el reloj del juego, controlando el avance del
 * tiempo en función del tiempo real transcurrido y de una velocidad
 * configurable.
 *
 * El día de juego comienza a las 6:00 y tiene una duración de 20 horas,
 * finalizando a las 2:00 del día siguiente.
 */
class GameClock {
    public:
	GameClock(GameTime start, double game_minutes_per_real_second);

	/**
	 * @brief Consulta el tiempo actual del juego.
	 *
	 * @return Copia del día, la hora y el minuto actuales.
	 */
	[[nodiscard]] GameTime now() const noexcept;

	/**
	 * @brief Avanza el reloj según el tiempo real transcurrido.
	 *
	 * @param real_dt Duración real desde la última actualización.
	 */
	void advance(std::chrono::duration<double> real_dt) noexcept;

	/**
	 * @brief Avanza una cantidad entera de minutos de juego.
	 *
	 * @param game_minutes Minutos de juego que se intentan avanzar.
	 */
	void advance_minutes(std::uint32_t game_minutes) noexcept;

	/**
	 * @brief Inicia el día siguiente a las 6:00.
	 */
	void jump_to_next_day() noexcept;

	/**
	 * @brief Cambia la velocidad de avance del reloj.
	 *
	 * @param game_minutes_per_real_second Minutos de juego por segundo real.
	 */
	void set_rate(double game_minutes_per_real_second) noexcept;

	GameClock(const GameClock &) = delete;
	GameClock &operator=(const GameClock &) = delete;
	GameClock(GameClock &&) = default;
	GameClock &operator=(GameClock &&) = default;

    private:
	GameTime current_;
	double accumulator_{ 0.0 };
	double rate_;
};
} // namespace domain::time

#endif //STARDEW_VALLEY_GAME_CLOCK_H
