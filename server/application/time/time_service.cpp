//
// Created by avril on 29/10/26.
//

#include "time_service.h"

#include <utility>

namespace application::time
{
TimeService::TimeService(domain::time::GameClock clock, TimeEvents &events)
	: clock_(std::move(clock))
	, events_(events)
{
}

void TimeService::update(std::chrono::duration<double> real_dt)
{
	if (paused_) {
		return;
	}

	// Guardo el estado anterior para detectar los cambios producidos
	// al avanzar el reloj.
	const domain::time::GameTime previous_time = clock_.now();
	clock_.advance(real_dt);
	const domain::time::GameTime current_time = clock_.now();

	if (previous_time.day != current_time.day) {
		events_.publish(DayChanged{ .old_day = previous_time.day,
					    .new_day = current_time.day });
	}

	if (previous_time.hour != current_time.hour) {
		events_.publish(HourChanged{ .old_time = previous_time,
					     .new_time = current_time });
	}

	if (!previous_time.is_day_ending() && current_time.is_day_ending()) {
		// El día termina sí o sí a las 2:00. Los jugadores que no estén
		// durmiendo son desmayados por el day service.
		events_.publish(DayEnding{ .time = current_time });
		sleep_until_next_day();
	}
}

void TimeService::sleep_until_next_day()
{
	const std::uint32_t old_day = clock_.now().day;
	clock_.jump_to_next_day();
	events_.publish(
		DayChanged{ .old_day = old_day, .new_day = clock_.now().day });
}

void TimeService::pause() noexcept
{
	paused_ = true;
}

void TimeService::resume() noexcept
{
	paused_ = false;
}

bool TimeService::is_paused() const noexcept
{
	return paused_;
}

void TimeService::set_speed(const double game_minutes_per_real_second) noexcept
{
	clock_.set_rate(game_minutes_per_real_second);
}

domain::time::GameTime TimeService::now() const noexcept
{
	return clock_.now();
}
} // namespace application::time
