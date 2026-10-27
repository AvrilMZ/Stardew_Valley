//
// Created by avril on 23/10/26.
//

#ifndef STARDEW_VALLEY_MOVEMENT_HANDLERS_H
#define STARDEW_VALLEY_MOVEMENT_HANDLERS_H

#include "server/application/ports/i_player_manager.h"
#include "server/infrastructure/game/command_handler.h"

namespace infrastructure::game
{
/**
 * @brief Registers the handlers for all movement-related client messages.
 */
class MovementHandlers final {
    public:
	static void
	register_handlers(CommandHandler &handler,
			  application::ports::IPlayerManager &players);
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_MOVEMENT_HANDLERS_H
