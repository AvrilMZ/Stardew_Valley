//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_I_LOCATABLE_H
#define STARDEW_VALLEY_I_LOCATABLE_H
#include "server/domain/world/map_position.h"

namespace domain::capabilities
{
class ILocatable {
public:
	ILocatable() = default;
	virtual ~ILocatable() = default;

	/**
	 * @brief Returns the entity's current position.
	 *
	 * @return The current map position of the entity.
	 */
	[[nodiscard]] virtual world::MapPosition get_position() const noexcept = 0;

	/**
	 * @brief Sets the entity's position.
	 *
	 * @param pos The new map position of the entity.
	 */
	virtual void set_position(world::MapPosition pos) = 0;

	ILocatable(const ILocatable &) = delete;
	ILocatable &operator=(const ILocatable &) = delete;
	ILocatable(ILocatable &&) = default;
	ILocatable &operator=(ILocatable &&) = default;
};
} // namespace domain::capabilities

#endif //STARDEW_VALLEY_I_LOCATABLE_H
