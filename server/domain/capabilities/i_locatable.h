//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_I_LOCATABLE_H
#define STARDEW_VALLEY_I_LOCATABLE_H
#include "../../../common/math/coordinate.h"

namespace domain::capabilities
{
class ILocatable {
public:
	virtual ~ILocatable() = default;

	/**
	 * @brief Returns the entity's current position.
	 *
	 * @return The current position of the entity.
	 */
	[[nodiscard]] virtual math::Coordinate get_position() const noexcept = 0;

	/**
	 * @brief Sets the entity's position.
	 *
	 * @param pos The new position of the entity.
	 */
	virtual void set_position(math::Coordinate pos) = 0;
};
} // namespace domain::capabilities

#endif //STARDEW_VALLEY_I_LOCATABLE_H
