#include "match_handlers.h"

#include <memory>

#include "common/protocol/client/opcode.h"
#include "common/protocol/server/message/msg_multiplayer_code.h"

using application::ClientRequest;

namespace infrastructure::game
{

void MatchHandlers::register_handlers(CommandHandler &handler,
				      const std::string &code,
				      ClientsMonitor &clients_monitor)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::MULTIPLAYER_CODE,
		[code, &clients_monitor](const ClientRequest &request) {
			handle_multiplayer_code_request(request, code,
							clients_monitor);
		});
}

void MatchHandlers::handle_multiplayer_code_request(
	const ClientRequest &request, const std::string &code,
	ClientsMonitor &clients_monitor)
{
	using Protocol::Server::Message::MultiplayerCode;
	clients_monitor.send_to(request.player_id,
				std::make_shared<MultiplayerCode>(code));
}

} // namespace infrastructure::game
