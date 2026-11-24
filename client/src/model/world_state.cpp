#include "world_state.h"

bool WorldState::is_game_completed() const
{
	return game_completed;
}

void WorldState::set_game_completed()
{
	game_completed = true;
}

const std::string &WorldState::get_multiplayer_code() const
{
	return multiplayer_code;
}

void WorldState::set_multiplayer_code(const std::string &code)
{
	multiplayer_code = code;
}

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

const std::vector<WorldState::CommunitySet> &
WorldState::get_community_sets() const
{
	return community_sets;
}
void WorldState::update_community_sets(const std::vector<CommunitySet> &new_sets)
{
	community_sets = new_sets;
}

const std::optional<PendingGift> &WorldState::get_pending_gift() const
{
	return pending_gift;
}

void WorldState::set_pending_gift(const PendingGift &gift)
{
	pending_gift = gift;
}

void WorldState::clear_pending_gift()
{
	pending_gift.reset();
}

ChatState &WorldState::chat()
{
	return chat_state;
}

const ChatState &WorldState::chat() const
{
	return chat_state;
}
