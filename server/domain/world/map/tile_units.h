#ifndef STARDEW_VALLEY_TILE_UNITS_H
#define STARDEW_VALLEY_TILE_UNITS_H

#include "common/math/coordinate.h"

namespace domain::world
{
/**
 * @brief Conversiones y verificaciones de unidades respecto de los tiles.
 */
class TileUnits final {
    public:
	TileUnits() = delete;

	/**
	 * @brief Posición exacta del comienzo de un tile.
	 *
	 * @param tile Tile del que se quiere la esquina inferior izquierda.
	 * @return Unidades correspondientes al comienzo del tile.
	 */
	[[nodiscard]] static math::Coordinate
	origin(const math::Coordinate &tile) noexcept;

	/**
	 * @brief Primer tile tocado por el área de una entidad en `units`.
	 *
	 * @param units Posición exacta en unidades del mundo.
	 * @return Tile inferior izquierdo del área de un tile.
	 */
	[[nodiscard]] static math::Coordinate
	first(const math::Coordinate &units) noexcept;

	/**
	 * @brief Último tile tocado por el área de una entidad en `units`.
	 *
	 * @param units Posición exacta en unidades del mundo.
	 * @return Tile superior derecho del área de un tile.
	 */
	[[nodiscard]] static math::Coordinate
	last(const math::Coordinate &units) noexcept;

	/**
	 * @brief Tile que la entidad ocupa en su mayor parte.
	 *
	 * @param units Posición exacta en unidades del mundo.
	 * @return Tile al que se redondea la posición al cruzar su mitad.
	 */
	[[nodiscard]] static math::Coordinate
	containing(const math::Coordinate &units) noexcept;

	/**
	 * @brief Comprueba si el área en unidades toca un tile.
	 *
	 * @param units Posición exacta en unidades del mundo.
	 * @param tile Tile que se quiere comprobar.
	 * @return true si el área de `units` toca `tile`.
	 */
	[[nodiscard]] static bool covers(const math::Coordinate &units,
					 const math::Coordinate &tile) noexcept;

	/**
	 * @brief Comprueba si dos áreas de un tile se solapan.
	 *
	 * @param units Posición exacta de la primera área.
	 * @param other_units Posición exacta de la segunda área.
	 * @return true si las áreas se solapan; false si sólo se tocan en un
	 * borde o están separadas.
	 */
	[[nodiscard]] static bool
	overlaps(const math::Coordinate &units,
		 const math::Coordinate &other_units) noexcept;

	/**
	 * @brief Comprueba si una posición está en el comienzo de un tile.
	 *
	 * @param units Posición exacta en unidades del mundo.
	 * @return true si ambas coordenadas son múltiplo de UNITS_PER_TILE;
	 * false en caso contrario.
	 */
	[[nodiscard]] static bool
	at_start(const math::Coordinate &units) noexcept;

    private:
	/**
	 * @brief División entera hacia abajo.
	 *
	 * @param value Valor a dividir.
	 * @param divisor Divisor, positivo.
	 * @return Cociente redondeado hacia abajo.
	 */
	[[nodiscard]] static int floor_div(int value, int divisor) noexcept;
};
} // namespace domain::world

#endif // STARDEW_VALLEY_TILE_UNITS_H
