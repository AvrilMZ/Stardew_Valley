#include "start_movement_cmd.h"

namespace application::command
{
using domain::player::Player;

StartMovementCommand::StartMovementCommand(player::PlayerManager &players,
					   const core::PlayerId id,
					   const core::Direction direction)
	: players_(players)
	, id_(id)
	, direction_(direction)
{
}

void StartMovementCommand::execute()
{
	Player *player = players_.find(id_);
	if (!player) {
		return;
	}

	player->set_direction(direction_);
	player->set_moving(true);
}
} // namespace application::command
