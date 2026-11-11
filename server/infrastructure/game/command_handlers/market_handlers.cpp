#include "market_handlers.h"

namespace infrastructure::game
{
void MarketHandlers::handle_sell(const application::ClientRequest &request,
				 application::market::MarketService &market)
{
	(void)request;
	(void)market;
}

void MarketHandlers::handle_buy(const application::ClientRequest &request,
				application::market::MarketService &market)
{
	(void)request;
	(void)market;
}

void MarketHandlers::handle_stock(const application::ClientRequest &request,
				  application::market::MarketService &market)
{
	(void)request;
	(void)market;
}

void MarketHandlers::register_handlers(
	CommandHandler &handler, application::market::MarketService &market)
{
	(void)handler;
	(void)market;
	//handler.register_handler(
	//	Protocol::Client::Message::Opcode::SELL_FROM_NPC,
	//	[&market](const application::ClientRequest &request) {
	//		handle_sell(request, market);
	//	});

	//handler.register_handler(
	//	Protocol::Client::Message::Opcode::BUY_FROM_NPC,
	//	[&market](const application::ClientRequest &request) {
	//		handle_buy(request, market);
	//	});

	//handler.register_handler(
	//	Protocol::Client::Message::Opcode::STOCK_FROM_NPC,
	//	[&market](const application::ClientRequest &request) {
	//		handle_stock(request, market);
	//	});
}
} // namespace infrastructure::game
