#ifndef STARDEW_VALLEY_MATCH_HANDLERS_H
#define STARDEW_VALLEY_MATCH_HANDLERS_H

#include <string>

#include "server/application/client_request.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{
class MatchHandlers final {
    private:
	using ClientsMonitor = infrastructure::net::ClientsMonitor;

    public:
	static void register_handlers(CommandHandler &handler,
				      const std::string &code,
				      ClientsMonitor &clients_monitor);

	MatchHandlers(const MatchHandlers &) = delete;
	MatchHandlers &operator=(const MatchHandlers &) = delete;

    private:
	static void handle_multiplayer_code_request(
		const application::ClientRequest &request,
		const std::string &code, ClientsMonitor &clients_monitor);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_MATCH_HANDLERS_H
