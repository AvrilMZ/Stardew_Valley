#ifndef STARDEW_VALLEY_MARKET_HANDLERS_H
#define STARDEW_VALLEY_MARKET_HANDLERS_H

#include "server/application/market/market_service.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{
class MarketHandlers final {
    public:
	MarketHandlers() = default;

	static void
	register_handlers(CommandHandler &handler,
			  application::market::MarketService &market,
			  infrastructure::net::ClientsMonitor &monitor);

	MarketHandlers(const MarketHandlers &) = delete;
	MarketHandlers &operator=(const MarketHandlers &) = delete;

    private:
	static void handle_sell(const application::ClientRequest &request,
				application::market::MarketService &market,
				infrastructure::net::ClientsMonitor &monitor);

	static void handle_buy(const application::ClientRequest &request,
			       application::market::MarketService &market,
			       infrastructure::net::ClientsMonitor &monitor);

	static void handle_stock(const application::ClientRequest &request,
				 application::market::MarketService &market,
				 infrastructure::net::ClientsMonitor &monitor);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_MARKET_HANDLERS_H
