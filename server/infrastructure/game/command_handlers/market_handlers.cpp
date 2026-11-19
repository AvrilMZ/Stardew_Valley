#include "market_handlers.h"

#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>

#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/msg_market_buy.h"
#include "common/protocol/client/message/msg_market_sell.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "server/application/market/trade_status.h"

using TradeStatus = application::market::TradeStatus;
using ChatUpdate = Protocol::Server::Message::ChatUpdate;

namespace
{
/**
 * @brief Texto que el comerciante le responde al jugador cuando rechaza una
 * compra o venta. El caso OK no está: el mensaje de éxito lo arma cada handler
 * con la cantidad y el total del TradeResult.
 */
const std::unordered_map<TradeStatus, std::string> TRADE_STATUS_TEXT = {
	{ TradeStatus::INVALID_QUANTITY, "La cantidad debe ser mayor a 0." },
	{ TradeStatus::TOO_FAR, "Estás muy lejos para comerciar conmigo." },
	{ TradeStatus::UNKNOWN_ITEM, "No conozco ese producto." },
	{ TradeStatus::NOT_SOLD, "Hoy no vendo eso." },
	{ TradeStatus::NOT_BOUGHT, "No compro eso." },
	{ TradeStatus::NOT_ENOUGH_GOLD, "No te alcanza el oro." },
	{ TradeStatus::INVENTORY_FULL, "No tenés lugar en el inventario." },
	{ TradeStatus::NOT_ENOUGH_ITEMS, "No tenés esa cantidad para vender." },
	{ TradeStatus::NOT_SELLABLE, "Eso no se puede vender." },
	{ TradeStatus::NOT_IN_INVENTORY, "Eso no está en tu inventario." },
	{ TradeStatus::ERROR, "No se pudo completar la operación." },
};

/**
 * @brief Devuelve el comerciante con el que habla el jugador.
 * Si no habla con ninguno, se lo avisa por chat y devuelve nullptr.
 */
const domain::market::Vendor *
current_vendor(const core::PlayerId player_id,
	       application::market::MarketService &market,
	       infrastructure::net::ClientsMonitor &monitor)
{
	const std::optional<std::string> vendor_id =
		market.talking_to(player_id);
	if (!vendor_id) {
		monitor.send_to(player_id,
				std::make_shared<ChatUpdate>(
					"Mercado",
					"Habla con un comerciante."));
		return nullptr;
	}
	return market.find_vendor(*vendor_id);
}

const std::string &trade_status_text(const TradeStatus status)
{
	const auto it = TRADE_STATUS_TEXT.find(status);
	if (it != TRADE_STATUS_TEXT.end()) {
		return it->second;
	} else {
		return TRADE_STATUS_TEXT.at(TradeStatus::ERROR);
	}
}
} // namespace

namespace infrastructure::game
{

void MarketHandlers::handle_sell(const application::ClientRequest &request,
				 application::market::MarketService &market,
				 infrastructure::net::ClientsMonitor &monitor)
{
	const auto *sell =
		dynamic_cast<const Protocol::Client::Message::Sell *>(
			request.msg.get());
	if (sell == nullptr) {
		return;
	}
	const domain::market::Vendor *vendor =
		current_vendor(request.player_id, market, monitor);
	if (!vendor) {
		return;
	}
	const application::market::TradeResult trade_result =
		market.sell(request.player_id, vendor->id,
			    core::ItemId{ sell->get_item_id() },
			    sell->get_quality(), sell->get_quantity());

	std::ostringstream text;

	if (trade_result.status == TradeStatus::OK) {
		text << "Vendiste " << trade_result.quantity << " "
		     << sell->get_item_id() << " por " << trade_result.total
		     << " monedas de oro.";
	} else {
		text << trade_status_text(trade_result.status);
	}
	monitor.send_to(request.player_id,
			std::make_shared<ChatUpdate>(vendor->name, text.str()));
}

void MarketHandlers::handle_buy(const application::ClientRequest &request,
				application::market::MarketService &market,
				infrastructure::net::ClientsMonitor &monitor)
{
	const auto *buy = dynamic_cast<const Protocol::Client::Message::Buy *>(
		request.msg.get());
	if (buy == nullptr) {
		return;
	}
	const domain::market::Vendor *vendor =
		current_vendor(request.player_id, market, monitor);
	if (!vendor) {
		return;
	}
	const application::market::TradeResult trade_result = market.buy(
		request.player_id, vendor->id,
		core::ItemId{ buy->get_item_id() }, buy->get_quantity());

	std::ostringstream text;

	if (trade_result.status == TradeStatus::OK) {
		text << "Compraste " << trade_result.quantity << " "
		     << buy->get_item_id() << " por " << trade_result.total
		     << " monedas de oro.";
	} else {
		text << trade_status_text(trade_result.status);
	}
	monitor.send_to(request.player_id,
			std::make_shared<ChatUpdate>(vendor->name, text.str()));
}

void MarketHandlers::handle_stock(const application::ClientRequest &request,
				  application::market::MarketService &market,
				  infrastructure::net::ClientsMonitor &monitor)
{
	const domain::market::Vendor *vendor =
		current_vendor(request.player_id, market, monitor);
	if (!vendor) {
		return;
	}
	if (!market.can_trade(request.player_id, vendor->id)) {
		monitor.send_to(
			request.player_id,
			std::make_shared<ChatUpdate>(
				vendor->name,
				TRADE_STATUS_TEXT.at(TradeStatus::TOO_FAR)));
		return;
	}
	std::ostringstream text;
	text << "CATÁLOGO DEL DÍA";
	for (const auto &entry : market.stock(vendor->id)) {
		text << "\n- " << entry.item_id.value() << ": "
		     << entry.buy_price << " monedas de oro";
	}
	monitor.send_to(request.player_id,
			std::make_shared<ChatUpdate>(vendor->name, text.str()));
}

void MarketHandlers::register_handlers(
	CommandHandler &handler, application::market::MarketService &market,
	infrastructure::net::ClientsMonitor &monitor)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::SELL,
		[&market, &monitor](const application::ClientRequest &request) {
			handle_sell(request, market, monitor);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::BUY,
		[&market, &monitor](const application::ClientRequest &request) {
			handle_buy(request, market, monitor);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::STOCK,
		[&market, &monitor](const application::ClientRequest &request) {
			handle_stock(request, market, monitor);
		});
}
} // namespace infrastructure::game
