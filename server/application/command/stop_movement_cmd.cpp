#include "stop_movement_cmd.h"

namespace application::command
{
using domain::player::Player;

StopMovementCommand::StopMovementCommand(player::PlayerManager &players,
					 const core::PlayerId id)
	: players_(players)
	, id_(id)
{
}

void StopMovementCommand::execute()
{
	Player *player = players_.find(id_);
	if (!player) {
		return;
	}
	player->set_moving(false);
}
} // namespace application::command
