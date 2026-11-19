#include <memory>
#include <utility>
#include <optional>

#include "common/queue.h"
#include "server_receiver.h"
#include "server/core/types.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/server_protocol.h"

namespace infrastructure::net
{

ServerReceiver::ServerReceiver(ServerProtocol &protocol,
			       infrastructure::lobby::LobbyHandler &lobby)
	: protocol(protocol)
	, lobby(lobby)
	, match()
{
}

void ServerReceiver::run()
{
	try {
		wait_for_match();

		match.requests->push(application::ClientRequest{
			application::ClientRequest::Type::Connected,
			match.player_id, match.character, nullptr });

		while (should_keep_running()) {
			std::unique_ptr<ClientMsg> msg =
				protocol.recv_message();
			match.requests->push(application::ClientRequest{
				application::ClientRequest::Type::Message,
				match.player_id, std::nullopt,
				std::move(msg) });
		}
	} catch (...) {
	}

	// Si el cliente no se conectó a ninguna partida, no hay que
	// informar a ningún gameloop su desconexión.
	if (match.requests != nullptr) {
		try {
			match.requests->push(application::ClientRequest{
				application::ClientRequest::Type::Disconnected,
				match.player_id, std::nullopt, nullptr });
		} catch (const ClosedQueue &) {
		} // El server se cerró
		match.clients_monitor->remove_client_queue(match.player_id);
	}
	// Se registra la desconexión ya sea desde el lobby o la partida.
	lobby.register_user_disconnection();
}

void ServerReceiver::wait_for_match()
{
	while (match.requests == nullptr) {
		std::unique_ptr<ClientMsg> msg = protocol.recv_message();
		match = lobby.handle_message(*msg);
	}
}

} // namespace infrastructure::net
