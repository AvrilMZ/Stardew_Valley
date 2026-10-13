//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_PLAYER_H
#define STARDEW_VALLEY_PLAYER_H
#include <string_view>
#include "../../../common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/capabilities/i_locatable.h"
#include "server/domain/capabilities/i_nameable.h"
#include "server/domain/capabilities/i_damageable.h"

namespace domain::player
{
class Player :
public capabilities::ILocatable,
public capabilities::INameable,
public capabilities::IDamageable {
public:
	Player(core::PlayerId id, std::string_view name);

	/**
	 * @return The ID of the player.
	 */
	[[nodiscard]] core::PlayerId get_id() const noexcept;

	/**
	 * @return The name of the player.
	 */
	[[nodiscard]] std::string_view get_name() const noexcept override;

	/**
	 * @return The current position of the player.
	 */
	[[nodiscard]] math::Coordinate get_position() const noexcept override;

	/**
	 * @return The current health of the player.
	 */
	[[nodiscard]] int get_health() const noexcept override;

	/**
	 * @brief Sets the player's position.
	 *
	 * @param p The new position of the player.
	 */
	void set_position(math::Coordinate p) override;

private:
	const core::PlayerId id_;
	const std::string_view name_;
	math::Coordinate pos_;
	int health_;
};
} // namespace domain::player

#endif //STARDEW_VALLEY_PLAYER_H
