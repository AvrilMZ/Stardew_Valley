#include "world_state.h"

void WorldState::update_game_time(const GameTime &snapshot_game_time)
{
	game_time = snapshot_game_time;
}

const WorldState::GameTime &WorldState::get_game_time() const
{
	return game_time;
}

PlayerManager &WorldState::players()
{
	return player_manager;
}

const PlayerManager &WorldState::players() const
{
	return player_manager;
}

Inventory &WorldState::inventory()
{
	return local_inventory;
}

const Inventory &WorldState::inventory() const
{
	return local_inventory;
}
