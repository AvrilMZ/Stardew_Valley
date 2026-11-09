#include "world_state.h"

const std::string &WorldState::get_multiplayer_code() const
{
	return multiplayer_code;
}

void WorldState::set_multiplayer_code(const std::string &code)
{
	multiplayer_code = code;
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

const WorldState::GameTime &WorldState::get_game_time() const
{
	return game_time;
}

void WorldState::update_game_time(const GameTime &snapshot_game_time)
{
	game_time = snapshot_game_time;
}

const WorldState::PlayerStats &WorldState::get_stats() const
{
	return local_stats;
}

void WorldState::update_stats(const PlayerStats &new_stats)
{
	local_stats = new_stats;
}

const std::vector<WorldState::TilledTile> &WorldState::get_tilled_tiles() const
{
	return tilled_tiles;
}

void WorldState::update_tilled_tiles(const std::vector<TilledTile> &new_tiles)
{
	tilled_tiles = new_tiles;
}
