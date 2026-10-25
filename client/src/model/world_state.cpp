#include "world_state.h"

PlayerManager &WorldState::players()
{
	return player_manager;
}

const PlayerManager &WorldState::players() const
{
	return player_manager;
}
