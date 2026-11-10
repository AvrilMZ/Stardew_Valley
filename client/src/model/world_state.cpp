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

void WorldState::update_map(uint32_t width, uint32_t height,
			    const std::vector<std::string> &new_paths,
			    const std::vector<MapTile> &new_tiles,
			    const std::vector<MapTile> &new_overlays,
			    const std::vector<MapTile> &new_elements)
{
	map_width = width;
	map_height = height;
	asset_paths = new_paths;
	tiles = new_tiles;
	overlays = new_overlays;
	elements = new_elements;
}

uint32_t WorldState::get_map_width() const
{
	return map_width;
}

uint32_t WorldState::get_map_height() const
{
	return map_height;
}

const std::vector<std::string> &WorldState::get_asset_paths() const
{
	return asset_paths;
}

const std::vector<WorldState::MapTile> &WorldState::get_map_tiles() const
{
	return tiles;
}

const std::vector<WorldState::MapTile> &WorldState::get_map_overlays() const
{
	return overlays;
}

const std::vector<WorldState::MapTile> &WorldState::get_map_elements() const
{
	return elements;
}

const std::vector<WorldState::TilledTile> &WorldState::get_tilled_tiles() const
{
	return tilled_tiles;
}

void WorldState::update_tilled_tiles(const std::vector<TilledTile> &new_tiles)
{
	tilled_tiles = new_tiles;
}
