//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_PLAYER_MANAGER_H
#define STARDEW_VALLEY_PLAYER_MANAGER_H
#include "server/application/ports/i_player_manager.h"
#include "server/domain/world/world.h"

namespace application::player
{
class PlayerManager final : public ports::IPlayerManager {
public:
	explicit PlayerManager(domain::world::World& world);

	domain::player::Player& add(core::PlayerId id, std::string name) override;
	void remove(core::PlayerId id) override;
	domain::player::Player* find(core::PlayerId id) override;
	std::vector<domain::player::Player*> all() override;

private:
	domain::world::World& world_;
};
} // namespace application::player

#endif //STARDEW_VALLEY_PLAYER_MANAGER_H
