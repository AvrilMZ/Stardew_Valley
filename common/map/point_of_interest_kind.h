#ifndef POINT_OF_INTEREST_KIND_H
#define POINT_OF_INTEREST_KIND_H

#include <cstdint>

/**
 * @brief Lugares que se marcan en el mapa general del juego.
 */
enum class PointOfInterestKind : std::uint8_t {
	Cabin,
	Merchant,
	CommunityCenter,
	DungeonEntrance,
};

#endif // POINT_OF_INTEREST_KIND_H
