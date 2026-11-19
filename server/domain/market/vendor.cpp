//
// Definición de los comerciantes del mercado.
//

#include "vendor.h"

#include <algorithm>
#include <cstdint>

namespace domain::market
{
namespace
{
std::uint64_t day_index(const std::uint32_t day) noexcept
{
	// El día 1 es el primero del juego, por lo que comienza en el bloque 0.
	if (day > 0) {
		return static_cast<std::uint64_t>(day - 1U);
	}
	return 0U;
}
} // namespace

bool Vendor::buys_item(const core::ItemId &item_id) const noexcept
{
	return std::ranges::find(buys, item_id) != buys.end();
}

bool Vendor::sells_item(const core::ItemId &item_id) const noexcept
{
	return std::ranges::find(sells, item_id) != sells.end();
}

std::vector<core::ItemId>
Vendor::stock_for(const std::uint32_t day, const std::size_t catalog_size) const
{
	if (catalog_rotation != CatalogRotation::Daily) {
		return sells;
	}

	if (sells.empty() || catalog_size == 0 ||
	    catalog_size >= sells.size()) {
		return sells;
	}

	// Desplaza el punto de inicio según el día y el tamaño del catálogo.
	const std::size_t start = static_cast<std::size_t>(
		(day_index(day) * static_cast<std::uint64_t>(catalog_size)) %
		static_cast<std::uint64_t>(sells.size()));

	// Recorre el stock desde el índice calculado, volviendo al principio
	// cuando alcanza el final del vector.
	std::vector<core::ItemId> stock;
	stock.reserve(catalog_size);
	for (std::size_t offset = 0; offset < catalog_size; ++offset) {
		stock.push_back(sells[(start + offset) % sells.size()]);
	}
	return stock;
}
} // namespace domain::market
