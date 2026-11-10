#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <memory>

#include "common/queue.h"
#include "common/socket.h"
#include "server_receiver.h"
#include "server_sender.h"
#include "server/infrastructure/lobby/lobby_handler.h"
#include "server/infrastructure/lobby/users_monitor.h"
#include "server/infrastructure/game/matches_monitor.h"
#include "server/infrastructure/network/server_protocol.h"

namespace infrastructure::net
{

class ClientHandler {
    public:
	using ServerMsg = ServerProtocol::ServerMsg;
	using LobbyHandler = infrastructure::lobby::LobbyHandler;

    private:
	Socket socket;
	core::PlayerId client_id;
	ServerProtocol protocol;
	Queue<std::shared_ptr<ServerMsg> > server_messages;
	LobbyHandler lobby;
	ServerReceiver receiver;
	ServerSender sender;

    public:
	ClientHandler(Socket &&skt, core::PlayerId client_id,
		      infrastructure::game::MatchesMonitor &matches_monitor,
		      infrastructure::lobby::UsersMonitor &users_monitor);

	void start();

	bool is_dead() const;

	core::PlayerId get_client_id() const;

	~ClientHandler();

	ClientHandler(const ClientHandler &) = delete;
	ClientHandler &operator=(const ClientHandler &) = delete;
};

} // namespace infrastructure::net

#endif // CLIENT_HANDLER_H
