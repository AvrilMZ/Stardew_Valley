#include "server/application/time/time_events.h"
#include "server/application/time/time_service.h"
#include "server/domain/time/game_clock.h"
#include "server/domain/time/game_time.h"

#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <utility>
#include <vector>

namespace
{
constexpr double GAME_MINUTES_PER_DAY = 20 * 60;
constexpr double TICK_SECONDS = 0.05;

double rate_for_day(const double real_minutes)
{
	return GAME_MINUTES_PER_DAY / (real_minutes * 60.0);
}

std::chrono::duration<double> tick()
{
	return std::chrono::duration<double>{ TICK_SECONDS };
}

int ticks_for_day(const double real_minutes)
{
	return static_cast<int>((real_minutes * 60.0) / TICK_SECONDS);
}

void advance_to_day_end(application::time::TimeService &service,
			const double real_minutes)
{
	const int total_ticks = ticks_for_day(real_minutes);
	for (int i = 0; i < total_ticks - 1; ++i) {
		service.update(tick());
	}
}

void advance_full_day(application::time::TimeService &service,
		      const double real_minutes)
{
	const int total_ticks = ticks_for_day(real_minutes);
	for (int i = 0; i < total_ticks; ++i) {
		service.update(tick());
	}
}
} // namespace

// Comprueba que la velocidad media configure una jornada de catorce minutos reales y avance a las 2:00.
TEST(TimeServiceTest, MediumSpeedLastsFourteenRealMinutesAndEndsTheDay)
{
	application::time::TimeEvents events;
	application::time::TimeService service(
		domain::time::GameClock{ domain::time::GameTime{},
					 rate_for_day(14.0) },
		events);

	EXPECT_TRUE(service.now() == (domain::time::GameTime{ 1, 6, 0 }));

	advance_to_day_end(service, 14.0);

	EXPECT_EQ(service.now().day, 1U);
	EXPECT_FALSE(service.now().is_day_ending());

	service.update(tick());

	EXPECT_TRUE(service.now() == (domain::time::GameTime{ 2, 6, 0 }));
}

// Comprueba que las velocidades lenta y rápida ajusten la duración real de la jornada.
TEST(TimeServiceTest, SlowAndFastSpeedsAdjustTheDayDuration)
{
	const std::array<double, 2> day_durations{ 21.0, 7.0 };

	for (const double real_minutes : day_durations) {
		SCOPED_TRACE(real_minutes);

		application::time::TimeEvents events;
		application::time::TimeService service(
			domain::time::GameClock{ domain::time::GameTime{},
						 rate_for_day(real_minutes) },
			events);

		advance_to_day_end(service, real_minutes);

		EXPECT_EQ(service.now().day, 1U);
		EXPECT_FALSE(service.now().is_day_ending());

		service.update(tick());

		EXPECT_TRUE(service.now() ==
			    (domain::time::GameTime{ 2, 6, 0 }));
	}
}

// Comprueba que se emitan los eventos horarios y los eventos de cambio/cierre del día.
TEST(TimeServiceTest, EmitsHourlyEventsAndDayEndingAtTwo)
{
	application::time::TimeEvents events;
	std::vector<domain::time::GameTime> hour_changes;
	std::vector<domain::time::GameTime> day_endings;
	std::vector<std::pair<std::uint32_t, std::uint32_t> > day_changes;

	events.on_hour_changed(
		[&hour_changes](const application::time::HourChanged &event) {
			hour_changes.push_back(event.new_time);
		});
	events.on_day_ending(
		[&day_endings](const application::time::DayEnding &event) {
			day_endings.push_back(event.time);
		});
	events.on_day_changed(
		[&day_changes](const application::time::DayChanged &event) {
			day_changes.emplace_back(event.old_day, event.new_day);
		});

	application::time::TimeService service(
		domain::time::GameClock{ domain::time::GameTime{},
					 rate_for_day(14.0) },
		events);

	advance_full_day(service, 14.0);

	ASSERT_EQ(hour_changes.size(), 20U);
	for (std::size_t i = 0; i < hour_changes.size(); ++i) {
		EXPECT_EQ(hour_changes[i].day, 1U);
		EXPECT_EQ(hour_changes[i].hour,
			  (7U + static_cast<std::uint32_t>(i)) % 24U);
		EXPECT_EQ(hour_changes[i].minute, 0U);
	}

	ASSERT_EQ(day_endings.size(), 1U);
	EXPECT_TRUE(day_endings.front() == (domain::time::GameTime{ 1, 2, 0 }));

	ASSERT_EQ(day_changes.size(), 1U);
	EXPECT_EQ(day_changes.front().first, 1U);
	EXPECT_EQ(day_changes.front().second, 2U);

	EXPECT_TRUE(service.now() == (domain::time::GameTime{ 2, 6, 0 }));
}
