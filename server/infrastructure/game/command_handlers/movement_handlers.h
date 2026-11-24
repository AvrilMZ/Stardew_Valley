//
// Created by avril on 23/10/26.
//

#ifndef STARDEW_VALLEY_MOVEMENT_HANDLERS_H
#define STARDEW_VALLEY_MOVEMENT_HANDLERS_H

#include "common/direction.h"
#include "server/application/player/player_manager.h"
#include "server/infrastructure/game/command_handler.h"

namespace infrastructure::game
{
/**
 * @brief Registers the handlers for all movement-related client messages.
 */
class MovementHandlers final {
    public:
	MovementHandlers() = default;

	static void
	register_handlers(CommandHandler &handler,
			  application::player::PlayerManager &players);

	MovementHandlers(const MovementHandlers &) = delete;
	MovementHandlers &operator=(const MovementHandlers &) = delete;

    private:
	static core::Direction
	to_domain_direction(common::Direction direction);
	static void
	handle_start_movement(application::player::PlayerManager &players,
			      const application::ClientRequest &request);
	static void
	handle_stop_movement(application::player::PlayerManager &players,
			     const application::ClientRequest &request);
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_MOVEMENT_HANDLERS_H
