//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_H
#define STARDEW_VALLEY_TILE_H
#include "server/core/types.h"
#include "server/domain/farming/crop.h"
#include "tile_properties.h"

#include <optional>
#include <string>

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

	/**
	 * @brief Datos visuales que el editor guarda para renderizar el tile.
	 */
	std::string asset_path{};
	int sprite_x{ 0 };
	int sprite_y{ 0 };
	int sprite_width{ 16 };
	int sprite_height{ 16 };
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_H
