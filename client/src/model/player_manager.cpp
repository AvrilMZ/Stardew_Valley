#include <algorithm>
#include <unordered_map>
#include <vector>

#include "player_manager.h"

void PlayerManager::set_local(uint16_t id)
{
	local_id = id;
}

uint16_t PlayerManager::get_local_id() const
{
	return local_id;
}

void PlayerManager::update(uint16_t id, int x, int y, Direction dir,
			   bool moving)
{
	auto [it, inserted] = players.try_emplace(id, x, y);
	it->second.update(x, y, dir, moving);
}

void PlayerManager::remove(uint16_t id)
{
	players.erase(id);
}

void PlayerManager::remove_missing(const std::vector<uint16_t> &present)
{
	for (auto it = players.begin(); it != players.end();) {
		bool still_connected = std::find(present.begin(), present.end(),
						 it->first) != present.end();
		if (still_connected)
			++it;
		else
			it = players.erase(it);
	}
}

const std::unordered_map<uint16_t, Player> &PlayerManager::get_all() const
{
	return players;
}

bool PlayerManager::has_local() const
{
	return players.find(local_id) != players.end();
}

const Player &PlayerManager::get_local() const
{
	return players.at(local_id);
}
