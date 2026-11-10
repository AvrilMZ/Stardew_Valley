//
// Created by avril on 29/10/26.
//

#include "game_clock.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace domain::time
{
constexpr std::uint32_t DAY_START_HOUR = 6;
constexpr std::uint32_t DAY_LENGTH_MINUTES = 20 * 60;

GameClock::GameClock(const GameTime start,
		     const double game_minutes_per_real_second)
	: current_(start)
	, rate_(game_minutes_per_real_second)
{
}

GameTime GameClock::now() const noexcept
{
	return current_;
}

void GameClock::advance(const std::chrono::duration<double> real_dt) noexcept
{
	// Se acumulan los minutos de juego correspondientes al tiempo real transcurrido.
	accumulator_ += real_dt.count() * rate_;

	// Se obtiene la cantidad de minutos completos que deben avanzar.
	// El epsilon compensa errores de precisión de punto flotante.
	const std::uint32_t whole_minutes =
		static_cast<std::uint32_t>(std::floor(
			accumulator_ +
			std::numeric_limits<double>::epsilon()));
	if (whole_minutes == 0) {
		return;
	}

	// Se conserva la fracción de minuto restante para la próxima actualización.
	accumulator_ = std::max(
		0.0, accumulator_ - static_cast<double>(whole_minutes));
	advance_minutes(whole_minutes);
}

void GameClock::advance_minutes(const std::uint32_t game_minutes) noexcept
{
	const std::uint32_t current_minutes = current_.minutes_into_day();
	const std::uint32_t minutes_until_day_end =
		DAY_LENGTH_MINUTES - current_minutes;

	// Evito pasarme de las 2:00
	const std::uint32_t target_minutes =
		current_minutes + std::min(game_minutes, minutes_until_day_end);
	const std::uint32_t target_hour =
		DAY_START_HOUR + target_minutes / 60;

	current_.hour = target_hour % 24;
	current_.minute = target_minutes % 60;
}

void GameClock::jump_to_next_day() noexcept
{
	current_.day += 1;
	current_.hour = DAY_START_HOUR;
	current_.minute = 0;
}

void GameClock::set_rate(const double game_minutes_per_real_second) noexcept
{
	rate_ = game_minutes_per_real_second;
}
} // namespace domain::time