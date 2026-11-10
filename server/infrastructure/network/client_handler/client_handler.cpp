#include "client_handler.h"

#include <memory>
#include <utility>
#include <iostream>

#include "common/socket.h"
#include "common/queue.h"
#include "server/infrastructure/network/server_protocol.h"

#define RDWR 2

namespace infrastructure::net
{

ClientHandler::ClientHandler(
	Socket &&skt, core::PlayerId client_id,
	infrastructure::game::MatchesMonitor &matches_monitor,
	infrastructure::lobby::UsersMonitor &users_monitor)
	: socket(std::move(skt))
	, client_id(client_id)
	, protocol(socket)
	, server_messages()
	, lobby(matches_monitor, users_monitor,
		PlayerHandle{ client_id, server_messages })
	, receiver(client_id, protocol, lobby)
	, sender(protocol, server_messages)
{
}

void ClientHandler::start()
{
	receiver.start();
	sender.start();
}

bool ClientHandler::is_dead() const
{
	return !receiver.is_alive() || !sender.is_alive();
}

core::PlayerId ClientHandler::get_client_id() const
{
	return client_id;
}

ClientHandler::~ClientHandler()
{
	if (!is_dead())
		socket.shutdown(RDWR); // TODO: CAMBIAR POR CONSTANTE
	socket.close();
	server_messages.close();
	receiver.stop();
	sender.stop();
	receiver.join();
	sender.join();
}

} // namespace infrastructure::net
