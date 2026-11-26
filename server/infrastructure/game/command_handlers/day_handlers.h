//
// Created by avril on 29/10/26.
//

#ifndef STARDEW_VALLEY_DAY_HANDLERS_H
#define STARDEW_VALLEY_DAY_HANDLERS_H

#include "server/application/day/day_service.h"
#include "server/infrastructure/game/command_handler.h"

namespace infrastructure::game
{
/**
 * @brief Registra los mensajes relacionados con el final del día.
 */
class DayHandlers final {
    public:
	static void
	register_handlers(CommandHandler &handler,
			  application::day::DayService &day_service);

    private:
	/**
	 * @brief El jugador confirmó que quiere dormir: se lo acuesta si
	 * todavía puede hacerlo.
	 */
	static void handle_day_ok(application::day::DayService &day_service,
				  const application::ClientRequest &request);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_DAY_HANDLERS_H
