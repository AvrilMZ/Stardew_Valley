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
/**
 * @brief Tipo de colisión definido por el editor.
 *
 * El tipo describe cómo se ubica el área de colisión dentro del sprite
 * (celda, base, parte superior o sprite completo). El servidor utiliza el
 * rectángulo explícito (`footprint` y `offset`) para resolver las colisiones.
 */
enum class CollisionType : std::uint8_t {
	None,
	Cell,
	Base,
	Top,
	Full,
};

/**
 * @brief Área de colisión de un tile o elemento del mapa.
 *
 * El rectángulo comienza en la posición del tile más el desplazamiento
 * (`offset_x`, `offset_y`) y tiene como tamaño `footprint_w` x `footprint_h`
 * medido en tiles.
 */
struct TileCollision {
	CollisionType type{ CollisionType::None };
	bool solid{ false };
	int footprint_w{ 1 };
	int footprint_h{ 1 };
	int offset_x{ 0 };
	int offset_y{ 0 };

	/**
	 * @brief Indica si el rectángulo de colisión cubre una coordenada.
	 *
	 * No considera el flag `solid`: permite consultar el área de un elemento
	 * que ya fue marcado como colisionable por otra vía.
	 *
	 * @param origin Posición del tile o elemento al que pertenece.
	 * @param coordinate Coordenada que se desea comprobar.
	 * @return true si `coordinate` cae dentro del rectángulo de colisión.
	 */
	[[nodiscard]] bool
	covers(const math::Coordinate origin,
	       const math::Coordinate coordinate) const noexcept
	{
		const int left = origin.x + offset_x;
		const int top = origin.y + offset_y;
		return coordinate.x >= left &&
		       coordinate.x < left + footprint_w &&
		       coordinate.y >= top && coordinate.y < top + footprint_h;
	}

	/**
	 * @brief Indica si la colisión sólida ocupa una coordenada.
	 *
	 * @param origin Posición del tile o elemento al que pertenece.
	 * @param coordinate Coordenada que se desea comprobar.
	 * @return true si la colisión es sólida y cubre la coordenada.
	 */
	[[nodiscard]] bool
	occupies(const math::Coordinate origin,
		 const math::Coordinate coordinate) const noexcept
	{
		return solid && covers(origin, coordinate);
	}
};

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
	 */
	int sprite_x{ 0 };
	int sprite_y{ 0 };
	int sprite_width{ 16 };
	int sprite_height{ 16 };

	/**
	 * @brief Colisión declarada por el editor para este tile.
	 */
	TileCollision collision{};
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_H
