#ifndef STARDEW_VALLEY_CHAT_HANDLERS_H
#define STARDEW_VALLEY_CHAT_HANDLERS_H

#include "server/application/client_request.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/application/ports/i_player_manager.h"

namespace infrastructure::game
{
class ChatHandlers final {
    private:
	using ClientsMonitor = infrastructure::net::ClientsMonitor;

    public:
	static void
	register_handlers(CommandHandler &handler,
			  application::ports::IPlayerManager &players,
			  ClientsMonitor &clients_monitor);

	ChatHandlers(const ChatHandlers &) = delete;
	ChatHandlers &operator=(const ChatHandlers &) = delete;

    private:
	static void
	handle_private_message(const application::ClientRequest &request,
			       application::ports::IPlayerManager &players,
			       ClientsMonitor &clients_monitor);

	static void
	handle_public_message(const application::ClientRequest &request,
			      application::ports::IPlayerManager &players,
			      ClientsMonitor &clients_monitor);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_CHAT_HANDLERS_H
