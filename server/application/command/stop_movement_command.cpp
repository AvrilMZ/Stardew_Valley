//
// Created by avril on 13/10/26.
//

#include "stop_move_command.h"

namespace application::command
{
StopMoveCommand::StopMoveCommand(ports::IPlayerManager &players, const core::PlayerId id)
	: players_(players)
	, id_(id)
{
}

void StopMoveCommand::execute()
{
	auto* player = players_.find(id_);
	if (!player) {
		return;
	}
	player->set_moving(false);
}
} // namespace application::command