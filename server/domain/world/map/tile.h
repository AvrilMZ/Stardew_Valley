//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_H
#define STARDEW_VALLEY_TILE_H
#include "common/map_sheet.h"
#include "common/math/coordinate.h"
#include "server/domain/farming/crop.h"
#include "server/domain/mining/mineral_node.h"
#include "common/tile_properties.h"

#include <cstdint>
#include <optional>

namespace domain::world
{
struct Tile {
	/**
	 * @brief Identificador de la hoja de sprites que usa este tile.
	 *
	 * El servidor no conoce rutas de imágenes: sólo conserva este ID para
	 * que el cliente sepa de qué hoja recortar el sprite.
	 */
	MapSheet asset_id{ MapSheet::NONE };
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
	 * @brief Piedra con mineral incrustado, si existe.
	 */
	std::optional<domain::mining::MineralNode> mineral{};

	/**
	 * @brief Recorte del sprite dentro de la hoja indicada por `asset_id`.
	 *
	 * Sólo se conserva para reenviar la información visual al cliente.
	 */
	int sprite_x{ 0 };
	int sprite_y{ 0 };
	int sprite_width{ 16 };
	int sprite_height{ 16 };
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_H
