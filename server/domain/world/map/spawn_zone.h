//
// Zonas rectangulares declaradas por el editor para el spawn de entidades.
//

#ifndef STARDEW_VALLEY_SPAWN_ZONE_H
#define STARDEW_VALLEY_SPAWN_ZONE_H

#include <cstdint>

#include "common/math/coordinate.h"

namespace domain::world
{
enum class SpawnZoneType : std::uint8_t {
	Minerals,
	Monsters,
};

/**
 * @brief Región rectangular del mapa donde pueden aparecer entidades.
 */
struct SpawnZone {
	SpawnZoneType type{ SpawnZoneType::Minerals };
	math::Coordinate origin{};
	int width{ 0 };
	int height{ 0 };

	[[nodiscard]] bool
	contains(const math::Coordinate coordinate) const noexcept
	{
		return coordinate.x >= origin.x &&
		       coordinate.x < origin.x + width &&
		       coordinate.y >= origin.y &&
		       coordinate.y < origin.y + height;
	}
};
} // namespace domain::world

#endif // STARDEW_VALLEY_SPAWN_ZONE_H
