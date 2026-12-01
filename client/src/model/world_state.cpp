#include "world_state.h"

PlayersState &WorldState::players()
{
	return match_players;
}

const PlayersState &WorldState::players() const
{
	return match_players;
}

MapState &WorldState::map()
{
	return current_map;
}

const MapState &WorldState::map() const
{
	return current_map;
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

ChatState &WorldState::chat()
{
	return chat_state;
}

const ChatState &WorldState::chat() const
{
	return chat_state;
}

CommunityState &WorldState::community()
{
	return community_state;
}

const CommunityState &WorldState::community() const
{
	return community_state;
}

DialogState &WorldState::dialogs()
{
	return dialog_state;
}

const DialogState &WorldState::dialogs() const
{
	return dialog_state;
}

MenuState &WorldState::menu()
{
	return menu_state;
}

const MenuState &WorldState::menu() const
{
	return menu_state;
}

SettingsState &WorldState::settings()
{
	return settings_state;
}

const SettingsState &WorldState::settings() const
{
	return settings_state;
}

ChestState &WorldState::chest()
{
	return chest_state;
}

const ChestState &WorldState::chest() const
{
	return chest_state;
}

WorldMapState &WorldState::world_map()
{
	return world_map_state;
}

const WorldMapState &WorldState::world_map() const
{
	return world_map_state;
}

SleepState &WorldState::sleep()
{
	return sleep_state;
}

const SleepState &WorldState::sleep() const
{
	return sleep_state;
}
