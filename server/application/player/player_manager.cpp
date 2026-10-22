//
// Created by avril on 13/10/26.
//
#include "player_manager.h"

namespace application::player
{
domain::player::Player& PlayerManager::add(core::PlayerId id, std::string name) {
	auto player = std::make_unique<domain::player::Player>(id, std::move(name));
	auto* raw = player.get();
	players_[id] = std::move(player);
	return *raw;
}

void PlayerManager::remove(const core::PlayerId id) {
	players_.erase(id);
}

domain::player::Player* PlayerManager::find(const core::PlayerId id) {
	if (const auto it = players_.find(id); it != players_.end()) {
		return it->second.get();
	}
	return nullptr;
}

std::vector<domain::player::Player*> PlayerManager::all() {
	std::vector<domain::player::Player*> out;
	out.reserve(players_.size());
	for (const auto& [id, p] : players_) {
		out.push_back(p.get());
	}
	return out;
}
} // namespace application::player