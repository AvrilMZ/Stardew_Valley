#include "chat_handlers.h"

#include <memory>
#include <string>

#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/msg_chat_private.h"
#include "common/protocol/client/message/msg_chat_public.h"
#include "common/protocol/server/message/msg_chat_update.h"

namespace infrastructure::game
{

void ChatHandlers::register_handlers(CommandHandler &handler,
				     application::player::PlayerManager &players,
				     ClientsMonitor &clients_monitor)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::CHAT_PRIVATE,
		[&players,
		 &clients_monitor](const application::ClientRequest &request) {
			handle_private_message(request, players,
					       clients_monitor);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHAT_PUBLIC,
		[&players,
		 &clients_monitor](const application::ClientRequest &request) {
			handle_public_message(request, players,
					      clients_monitor);
		});
}

void ChatHandlers::handle_private_message(
	const application::ClientRequest &request,
	application::player::PlayerManager &players,
	ClientsMonitor &clients_monitor)
{
	using Protocol::Server::Message::ChatUpdate;
	using Protocol::Client::Message::ChatPrivate;

	const auto *chat = dynamic_cast<const ChatPrivate *>(request.msg.get());
	if (chat == nullptr) {
		return;
	}
	const auto &sender = players.find(request.player_id);
	if (!sender) {
		return;
	}
	const std::string sender_name{ sender->get_name() };

	for (const auto &player : players.all()) {
		// cppcheck-suppress useStlAlgorithm
		if (player->get_name() == chat->get_target()) {
			clients_monitor.send_to(
				player->get_id(),
				std::make_shared<ChatUpdate>(sender_name,
							     chat->get_text()));
			return;
		}
	}
	clients_monitor.send_to(
		request.player_id,
		std::make_shared<ChatUpdate>("Sistema",
					     "No hay ningún jugador llamado " +
						     chat->get_target()));
}

void ChatHandlers::handle_public_message(
	const application::ClientRequest &request,
	application::player::PlayerManager &players,
	ClientsMonitor &clients_monitor)
{
	using Protocol::Server::Message::ChatUpdate;
	using Protocol::Client::Message::ChatPublic;

	const auto *chat = dynamic_cast<const ChatPublic *>(request.msg.get());
	if (chat == nullptr) {
		return;
	}
	const auto &sender = players.find(request.player_id);
	if (!sender) {
		return;
	}
	const std::string sender_name{ sender->get_name() };

	clients_monitor.broadcast_except(
		request.player_id,
		std::make_shared<ChatUpdate>(sender_name, chat->get_text()));
}

} // namespace infrastructure::game
