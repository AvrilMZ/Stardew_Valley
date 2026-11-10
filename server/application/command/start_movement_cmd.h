//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_START_MOVEMENT_COMMAND_H
#define STARDEW_VALLEY_START_MOVEMENT_COMMAND_H
#include "i_command.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"

namespace application::command
{
class StartMovementCommand final : public ICommand {
    public:
	StartMovementCommand(ports::IPlayerManager &players, core::PlayerId id,
			     core::Direction direction);

	void execute() override;

	StartMovementCommand(const StartMovementCommand &) = delete;
	StartMovementCommand &operator=(const StartMovementCommand &) = delete;

    private:
	ports::IPlayerManager &players_;
	core::PlayerId id_;
	core::Direction direction_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_START_MOVEMENT_COMMAND_H
