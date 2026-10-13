//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_MOVE_COMMAND_H
#define STARDEW_VALLEY_MOVE_COMMAND_H
#include "i_command.h"
#include "common/math/coordinate.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"

namespace application::command
{
class MoveCommand final : public ICommand {
public:
	MoveCommand(core::PlayerId id, math::Coordinate target);

	void execute() override
	{
		if (const auto player = players_.find(id_)) {
			player->set_position(target_);
		}
	}

private:
	ports::IPlayerManager &players_; // CHECK
	core::PlayerId id_;
	math::Coordinate target_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_MOVE_COMMAND_H
