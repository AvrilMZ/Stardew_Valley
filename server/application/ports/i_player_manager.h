//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_I_PLAYER_MANAGER_H
#define STARDEW_VALLEY_I_PLAYER_MANAGER_H

#include "common/customization/character.h"
#include "server/core/types.h"
#include "server/domain/player/player.h"

#include <vector>

namespace application::ports
{
class IPlayerManager {
    public:
	IPlayerManager() = default;
	virtual ~IPlayerManager() = default;

	/**
	 * @brief Adds a player to the collection.
	 *
	 * @param id The unique identifier of the player.
	 * @param character Character of the player (name and appearance).
	 * @return A reference to the newly added player.
	 */
	virtual domain::player::Player &
	add(core::PlayerId id, const Customization::Character &character) = 0;

	/**
	 * @brief Removes a player from the collection.
	 *
	 * @param id The unique identifier of the player to remove.
	 */
	virtual void remove(core::PlayerId id) = 0;

	/**
	 * @brief Finds a player by their identifier.
	 *
	 * @param id The unique identifier of the player to find.
	 * @return A pointer to the player if found, or nullptr if no player with the given identifier exists.
	 */
	[[nodiscard]] virtual domain::player::Player *
	find(core::PlayerId id) = 0;

	/**
	 * @brief Returns all players in the collection.
	 *
	 * @return A vector of pointers to the players in the collection.
	 */
	[[nodiscard]] virtual std::vector<domain::player::Player *> all() = 0;

	IPlayerManager(const IPlayerManager &) = delete;
	IPlayerManager &operator=(const IPlayerManager &) = delete;
};
} // namespace application::ports

#endif //STARDEW_VALLEY_I_PLAYER_MANAGER_H
