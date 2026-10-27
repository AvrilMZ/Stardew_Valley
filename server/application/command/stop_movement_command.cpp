//
// Created by avril on 13/10/26.
//

#include "stop_movement_command.h"

namespace application::command
{
StopMovementCommand::StopMovementCommand(ports::IPlayerManager &players,
					 const core::PlayerId id)
	: players_(players)
	, id_(id)
{
}

void StopMovementCommand::execute()
{
	auto *player = players_.find(id_);
	if (!player) {
		return;
	}
	player->set_moving(false);
}
} // namespace application::command
