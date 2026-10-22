//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_H
#define STARDEW_VALLEY_TILE_H
#include "server/core/types.h"
#include "tile_properties.h"

namespace domain::world
{
struct Tile {
	core::VisualTileId id{0}; // 'opaque data type' para el server
	TileProperties properties{};
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_H
