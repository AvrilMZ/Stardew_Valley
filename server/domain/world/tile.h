//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_H
#define STARDEW_VALLEY_TILE_H
#include "server/core/types.h"
#include "server/domain/farming/crop.h"
#include "tile_properties.h"

#include <optional>

namespace domain::world
{
struct Tile {
	core::VisualTileId id{0}; // 'opaque data type' para el server
	TileProperties properties{};

	/**
	 * @brief Indica si el suelo ya fue labrado.
	 *
	 * El flag describe su estado actual. Un tile no labrado no puede
	 * cultivarse aunque su tipo sea plantable.
	 */
	bool tilled{ false };

	/**
	 * @brief Cultivo vivo plantado en el tile, si existe.
	 */
	std::optional<domain::farming::Crop> crop{};
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_H
