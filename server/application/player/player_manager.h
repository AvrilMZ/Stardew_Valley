//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_PLAYER_MANAGER_H
#define STARDEW_VALLEY_PLAYER_MANAGER_H
#include "server/application/player/player_initializer.h"
#include "server/application/ports/i_player_manager.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"

namespace application::player
{
class PlayerManager final : public ports::IPlayerManager {
    public:
	PlayerManager(domain::world::World &world,
		      PlayerInitializer &initializer);

	domain::player::Player &add(core::PlayerId id,
				    std::string name) override;
	void remove(core::PlayerId id) override;
	domain::player::Player *find(core::PlayerId id) override;
	std::vector<domain::player::Player *> all() override;

	PlayerManager(const PlayerManager &) = delete;
	PlayerManager &operator=(const PlayerManager &) = delete;

    private:
	void place_starting_bed(domain::player::Player &player);

	domain::world::World &world_;
	PlayerInitializer &initializer_;
	core::PlaceableId next_placeable_id_{ 1 };
};
} // namespace application::player

#endif //STARDEW_VALLEY_PLAYER_MANAGER_H
