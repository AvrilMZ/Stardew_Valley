//
// Created by avril on 29/10/26.
//

#ifndef STARDEW_VALLEY_GAME_TIME_H
#define STARDEW_VALLEY_GAME_TIME_H
#include <cstdint>

namespace domain::time
{
/**
 * @brief Representa el estado temporal del juego, incluyendo el día,
 * la hora y los minutos actuales.
 */
struct GameTime {
	std::uint32_t day{ 1 };
	std::uint32_t hour{ 6 }; // 0-23
	std::uint32_t minute{ 0 }; // 0-59

	/**
	 * @brief Calcula cuántos minutos pasaron desde las 6:00.
	 *
	 * @return Minutos transcurridos desde el comienzo del día de juego.
	 */
	[[nodiscard]] std::uint32_t minutes_into_day() const noexcept
	{
		const std::uint32_t adjusted_hour = hour < 6 ? hour + 24 : hour;
		return (adjusted_hour - 6) * 60 + minute;
	}

	/**
	 * @brief Comprueba si el reloj llegó al límite del día.
	 *
	 * @return `true` si son las 2:00; de lo contrario, `false`.
	 */
	[[nodiscard]] bool is_day_ending() const noexcept
	{
		return hour == 2 && minute == 0;
	}

	friend bool operator==(const GameTime &, const GameTime &) = default;
};
} // namespace domain::time

#endif //STARDEW_VALLEY_GAME_TIME_H
