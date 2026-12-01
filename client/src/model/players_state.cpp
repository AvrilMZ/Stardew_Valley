#include "players_state.h"

#include <algorithm>

void PlayersState::set_local(uint16_t id)
{
	local_id = id;
}

bool PlayersState::has_local() const
{
	return players.find(local_id) != players.end();
}

bool PlayersState::is_local(uint16_t id) const
{
	return has_local() && id == local_id;
}

const Customization::Character *PlayersState::get_character(uint16_t id) const
{
	auto it = characters.find(id);
	if (it == characters.end()) {
		return nullptr;
	} else {
		return &it->second;
	}
}

bool PlayersState::has_character(uint16_t id) const
{
	return characters.find(id) != characters.end();
}

const Customization::Character &PlayersState::character_of(uint16_t id) const
{
	return characters.at(id);
}

void PlayersState::update_characters(
	const std::vector<PlayerCharacter> &new_characters)
{
	for (const auto &player : new_characters) {
		characters[player.id] = player.character;
	}
}

const Customization::Character *PlayersState::get_local_character() const
{
	return get_character(local_id);
}

void PlayersState::update(uint16_t id, int x, int y, common::Direction dir,
			  bool moving)
{
	auto it = players.try_emplace(id, x, y).first;
	it->second.update(x, y, dir, moving);
}

void PlayersState::remove_missing(const std::vector<uint16_t> &present)
{
	auto it = players.begin();
	while (it != players.end()) {
		bool still_connected = std::find(present.begin(), present.end(),
						 it->first) != present.end();
		if (still_connected)
			++it;
		else
			it = players.erase(it);
	}
}

void PlayersState::start_local_tool_use(ToolAction action)
{
	start_tool_use(local_id, action);
}

void PlayersState::local_took_hit()
{
	auto it = players.find(local_id);
	if (it != players.end()) {
		it->second.take_hit();
	}
}

void PlayersState::start_tool_use(uint16_t id, ToolAction action)
{
	auto it = players.find(id);
	if (it != players.end())
		it->second.start_tool_use(action);
}

const std::unordered_map<uint16_t, Player> &PlayersState::get_all() const
{
	return players;
}

const Player &PlayersState::get_local() const
{
	return players.at(local_id);
}
