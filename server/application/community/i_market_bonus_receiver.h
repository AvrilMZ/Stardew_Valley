//
// Puertos usados por las recompensas del centro comunitario.
//

#ifndef STARDEW_VALLEY_I_MARKET_BONUS_RECEIVER_H
#define STARDEW_VALLEY_I_MARKET_BONUS_RECEIVER_H

namespace application::community
{
/**
 * @brief Destino de los bonos de mercado otorgados por el centro comunitario.
 */
class IMarketBonusReceiver {
    public:
	IMarketBonusReceiver() = default;
	virtual ~IMarketBonusReceiver() = default;

	/**
	 * @brief Programa un descuento y un bonus de venta para el día siguiente.
	 *
	 * @param discount Fracción de descuento en [0, 1) sobre el precio de compra.
	 * @param sell_bonus Multiplicador del precio de venta.
	 */
	virtual void apply_next_day_bonus(double discount,
					  double sell_bonus) = 0;

	IMarketBonusReceiver(const IMarketBonusReceiver &) = delete;
	IMarketBonusReceiver &operator=(const IMarketBonusReceiver &) = delete;
};
} // namespace application::community

#endif // STARDEW_VALLEY_I_MARKET_BONUS_RECEIVER_H
