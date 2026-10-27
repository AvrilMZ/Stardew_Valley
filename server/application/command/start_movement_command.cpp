//
// Created by avril on 13/10/26.
//
#include "move_command.h"

namespace application::command
{
MoveCommand::MoveCommand(ports::IPlayerManager& players, const core::PlayerId id, const core::Direction direction)
	: players_(players)
	, id_(id)
	, direction_(direction)
{
}

void MoveCommand::execute() {
	auto* player = players_.find(id_);
	if (!player) {
		return;
	}

	player->set_direction(direction_);
	player->set_moving(true);
}
} // namespace application::command