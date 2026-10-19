//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_STOP_MOVE_COMMAND_H
#define STARDEW_VALLEY_STOP_MOVE_COMMAND_H
#include "i_command.h"
#include "server/application/ports/i_player_manager.h"

namespace application::command
{
class StopMoveCommand final : public ICommand {
public:
	StopMoveCommand(ports::IPlayerManager& players, core::PlayerId id);

	void execute() override;

private:
	ports::IPlayerManager& players_;
	core::PlayerId id_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_STOP_MOVE_COMMAND_H
