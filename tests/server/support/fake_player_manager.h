#ifndef STARDEW_VALLEY_FAKE_PLAYER_MANAGER_H
#define STARDEW_VALLEY_FAKE_PLAYER_MANAGER_H

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/customization/character.h"
#include "server/application/ports/i_player_manager.h"
#include "server/domain/world/map_position.h"

namespace tests
{
class FakePlayerManager final : public application::ports::IPlayerManager {
    public:
	domain::player::Player &
	add(const core::PlayerId id,
	    const Customization::Character &character) override
	{
		auto player = std::make_unique<domain::player::Player>(
			id, character, domain::world::MapPosition{});
		auto *raw = player.get();
		players_[id] = std::move(player);
		return *raw;
	}

	void remove(const core::PlayerId id) override
	{
		players_.erase(id);
	}

	domain::player::Player *find(const core::PlayerId id) override
	{
		const auto it = players_.find(id);
		return it == players_.end() ? nullptr : it->second.get();
	}

	std::vector<domain::player::Player *> all() override
	{
		std::vector<domain::player::Player *> result;
		result.reserve(players_.size());
		for (auto &entry : players_) {
			// cppcheck-suppress useStlAlgorithm
			result.push_back(entry.second.get());
		}
		return result;
	}

    private:
	std::unordered_map<core::PlayerId,
			   std::unique_ptr<domain::player::Player> >
		players_;
};
} // namespace tests

#endif // STARDEW_VALLEY_FAKE_PLAYER_MANAGER_H
