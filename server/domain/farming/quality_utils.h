//
// Created by avril on 2/11/26.
//

#ifndef STARDEW_VALLEY_QUALITY_H
#define STARDEW_VALLEY_QUALITY_H

#include "common/quality.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace domain::farming
{
class QualityUtils {
    public:
	/**
	 * @brief Clave usada en la configuración para una calidad.
	 */
	[[nodiscard]] static std::string_view
	quality_key(Quality quality) noexcept;

	/**
	 * @brief Traduce un puntaje de 0 a 1 a una de las cinco calidades.
	 *
	 * El puntaje combina la eficiencia de riego, la rapidez de cosecha y la
	 * suerte. Los cortes son inclusivos hacia arriba: un puntaje exactamente
	 * en el umbral obtiene la calidad superior.
	 */
	[[nodiscard]] static Quality quality_from_score(double score) noexcept;

	/**
	 * @brief Obtiene el multiplicador de precio de una calidad.
	 *
	 * Usa los multiplicadores configurados en `GameConfig` y cae en los
	 * valores por defecto del juego si la clave no está definida.
	 */
	[[nodiscard]] static double
	quality_multiplier(Quality quality,
			   const std::unordered_map<std::string, double>
				   &multipliers) noexcept;

	/**
	 * @brief Calcula el precio de venta de una unidad con la calidad aplicada.
	 *
	 * Multiplica el precio base del producto por el multiplicador de la
	 * calidad obtenida y redondea al entero más cercano.
	 *
	 * @param base_price Precio de venta base por unidad.
	 * @param quality Calidad obtenida en la cosecha.
	 * @param multipliers Multiplicadores configurados por calidad.
	 * @return Precio final por unidad, o 0 si el precio base no es positivo.
	 */
	[[nodiscard]] static std::int32_t
	adjusted_price(std::int32_t base_price, Quality quality,
		       const std::unordered_map<std::string, double>
			       &multipliers) noexcept;

    private:
	static std::size_t index_of(Quality quality) noexcept;
};
} // namespace domain::farming

#endif // STARDEW_VALLEY_QUALITY_H
