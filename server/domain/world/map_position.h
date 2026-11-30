//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_MAP_POSITION_H
#define STARDEW_VALLEY_MAP_POSITION_H
#include "common/math/coordinate.h"
#include "server/core/types.h"

namespace domain::world
{
struct MapPosition {
	core::MapId map_id{};
	math::Coordinate coordinate{};

	friend bool operator==(const MapPosition &,
			       const MapPosition &) = default;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_MAP_POSITION_H
