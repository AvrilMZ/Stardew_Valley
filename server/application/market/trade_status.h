#ifndef TRADE_STATUS_H
#define TRADE_STATUS_H

#include <cstdint>

namespace application::market
{

/**
 * @brief Motivo del resultado de una operación de compra o venta.
 */
enum class TradeStatus : uint8_t {
	OK,
	INVALID_QUANTITY,
	TOO_FAR,
	UNKNOWN_ITEM,
	NOT_SOLD,
	NOT_BOUGHT,
	NOT_ENOUGH_GOLD,
	INVENTORY_FULL,
	NOT_ENOUGH_ITEMS,
	NOT_SELLABLE,
	NOT_IN_INVENTORY,
	ANIMAL_LIMIT_REACHED,
	ANIMAL_NOT_FOUND,
	ERROR
};

} // namespace application::market

#endif // TRADE_STATUS_H
