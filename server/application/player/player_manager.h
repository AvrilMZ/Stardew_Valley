//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_PLAYER_MANAGER_H
#define STARDEW_VALLEY_PLAYER_MANAGER_H

#include <vector>

#include "common/customization/character.h"
#include "server/application/player/player_initializer.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"

namespace application::player
{
class PlayerManager final {
    public:
	PlayerManager(domain::world::World &world,
		      PlayerInitializer &initializer);

	/**
	 * @brief Adds a player to the collection.
	 *
	 * @param id The unique identifier of the player.
	 * @param character Character of the player (name and appearance).
	 * @return A reference to the newly added player.
	 */
	domain::player::Player &add(core::PlayerId id,
				    const Customization::Character &character);

	/**
	 * @brief Removes a player from the collection.
	 *
	 * @param id The unique identifier of the player to remove.
	 */
	void remove(core::PlayerId id);

	/**
	 * @brief Finds a player by their identifier.
	 *
	 * @param id The unique identifier of the player to find.
	 * @return A pointer to the player if found, or nullptr if no player with the given identifier exists.
	 */
	domain::player::Player *find(core::PlayerId id);

	/**
	 * @brief Returns all players in the collection.
	 *
	 * @return A vector of pointers to the players in the collection.
	 */
	std::vector<domain::player::Player *> all();

	PlayerManager(const PlayerManager &) = delete;
	PlayerManager &operator=(const PlayerManager &) = delete;

    private:
	domain::world::World &world_;
	PlayerInitializer &initializer_;
};
} // namespace application::player

#endif //STARDEW_VALLEY_PLAYER_MANAGER_H
