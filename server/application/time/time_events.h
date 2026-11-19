#ifndef STARDEW_VALLEY_TIME_EVENTS_H
#define STARDEW_VALLEY_TIME_EVENTS_H

#include "server/domain/time/game_time.h"

#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace application::time
{
struct HourChanged {
	domain::time::GameTime old_time;
	domain::time::GameTime new_time;
};

struct DayEnding {
	domain::time::GameTime time;
};

struct DayChanged {
	std::uint32_t old_day;
	std::uint32_t new_day;
};

/**
 * @brief Guarda y despacha los handlers de eventos de tiempo del juego.
 */
class TimeEvents {
    public:
	TimeEvents() = default;

	/**
	 * @brief Registra un handler para cambios de hora.
	 * 
	 * @param handler Función que recibe el cambio de hora.
	 */
	void on_hour_changed(std::function<void(const HourChanged &)> handler)
	{
		hour_changed_.push_back(std::move(handler));
	}

	/**
	 * @brief Registra un handler para el final del día.
	 * 
	 * @param handler Función que recibe el evento de final del día.
	 */
	void on_day_ending(std::function<void(const DayEnding &)> handler)
	{
		day_ending_.push_back(std::move(handler));
	}

	/**
	 * @brief Registra un handler para cambios de día.
	 * 
	 * @param handler Función que recibe el día anterior y el nuevo.
	 */
	void on_day_changed(std::function<void(const DayChanged &)> handler)
	{
		day_changed_.push_back(std::move(handler));
	}

	void publish(const HourChanged &event) const
	{
		for (const std::function<void(const HourChanged &)> &handler :
		     hour_changed_) {
			handler(event);
		}
	}

	void publish(const DayEnding &event) const
	{
		for (const std::function<void(const DayEnding &)> &handler :
		     day_ending_) {
			handler(event);
		}
	}

	void publish(const DayChanged &event) const
	{
		for (const std::function<void(const DayChanged &)> &handler :
		     day_changed_) {
			handler(event);
		}
	}

	TimeEvents(const TimeEvents &) = delete;
	TimeEvents &operator=(const TimeEvents &) = delete;

    private:
	std::vector<std::function<void(const HourChanged &)> > hour_changed_;
	std::vector<std::function<void(const DayEnding &)> > day_ending_;
	std::vector<std::function<void(const DayChanged &)> > day_changed_;
};
} // namespace application::time

#endif // STARDEW_VALLEY_TIME_EVENTS_H
