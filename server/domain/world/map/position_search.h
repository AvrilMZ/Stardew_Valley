#ifndef STARDEW_VALLEY_POSITION_SEARCH_H
#define STARDEW_VALLEY_POSITION_SEARCH_H

#include <optional>
#include <vector>

#include "common/math/coordinate.h"

namespace domain::world
{
class Map;

/**
 * @brief Operaciones de búsqueda de tiles.
 */
class PositionSearch final {
    public:
	PositionSearch() = delete;

	/**
	 * @brief Lista tiles libres para una entidad de un tile.
	 *
	 * Descarta portales y minerales; la ocupación dinámica la decide cada
	 * servicio con sus propias entidades.
	 *
	 * @param map Mapa a recorrer.
	 * @return Coordenadas disponibles, en orden de fila.
	 */
	[[nodiscard]] static std::vector<math::Coordinate>
	find_free_tiles(const Map &map);

	/**
	 * @brief Lista tiles libres para una entidad más ancha que un tile.
	 *
	 * @param map Mapa a recorrer.
	 * @return Coordenadas donde cabe el área completa, sin portal ni mineral.
	 */
	[[nodiscard]] static std::vector<math::Coordinate>
	find_free_area_tiles(const Map &map);

	/**
	 * @brief Busca un tile caminable cerca de una coordenada.
	 *
	 * @param map Mapa a recorrer.
	 * @param origin Coordenada de referencia.
	 * @return Primer tile caminable, o `std::nullopt` si no hay ninguno.
	 */
	[[nodiscard]] static std::optional<math::Coordinate>
	find_walkable_near(const Map &map, const math::Coordinate &origin);

	/**
	 * @brief Busca un tile libre cerca de una coordenada.
	 *
	 * @param map Mapa a recorrer.
	 * @param origin Coordenada de referencia.
	 * @return Tile donde cabe una entidad de un tile, o `std::nullopt`.
	 */
	[[nodiscard]] static std::optional<math::Coordinate>
	find_free_near(const Map &map, const math::Coordinate &origin);

	/**
	 * @brief Busca el spawn por defecto de un mapa.
	 *
	 * @param map Mapa a recorrer.
	 * @return El centro si es caminable, el primer tile caminable o
	 * `std::nullopt` si el mapa no tiene ninguno.
	 */
	[[nodiscard]] static std::optional<math::Coordinate>
	find_default(const Map &map);
};
} // namespace domain::world

#endif // STARDEW_VALLEY_POSITION_SEARCH_H
