//
// Definición de los comerciantes del mercado.
//

#ifndef STARDEW_VALLEY_VENDOR_H
#define STARDEW_VALLEY_VENDOR_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "server/core/types.h"

namespace domain::market
{
/**
 * @brief Frecuencia con la que cambia el catálogo de un vendedor.
 */
enum class CatalogRotation : std::uint8_t {
	None,
	Daily,
};

/**
 * @brief Vendedor neutral del mapa del mercado.
 *
 * `buys` contiene los items que el vendedor compra al jugador y `sells`
 * los items que le ofrece. Los IDs se resuelven contra el catálogo de
 * items al construir el servicio de mercado.
 */
struct Vendor {
	std::string id;
	std::string name;
	std::string role;
	std::vector<core::ItemId> buys;
	std::vector<core::ItemId> sells;
	CatalogRotation catalog_rotation{ CatalogRotation::None };

	/**
	 * @brief Indica si el vendedor compra un item.
	 */
	[[nodiscard]] bool
	buys_item(const core::ItemId &item_id) const noexcept;

	/**
	 * @brief Indica si el vendedor vende un item.
	 */
	[[nodiscard]] bool
	sells_item(const core::ItemId &item_id) const noexcept;

	/**
	 * @brief Obtiene el catálogo de venta disponible para un día.
	 *
	 * Los vendedores con rotación diaria muestran bloques consecutivos de
	 * `catalog_size` productos. El primer día muestra el primer bloque y
	 * cada día avanza al siguiente, volviendo al comienzo al agotar la
	 * lista. Los vendedores sin rotación ofrecen siempre todos sus
	 * productos.
	 *
	 * @param day Día de juego actual. El día 1 es el primero.
	 * @param catalog_size Cantidad máxima de productos por día.
	 * @return IDs de los productos disponibles.
	 */
	[[nodiscard]] std::vector<core::ItemId>
	stock_for(std::uint32_t day, std::size_t catalog_size) const;
};
} // namespace domain::market

#endif // STARDEW_VALLEY_VENDOR_H
