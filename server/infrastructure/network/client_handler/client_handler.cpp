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
	Socket &&skt, infrastructure::game::MatchesMonitor &matches_monitor,
	infrastructure::lobby::UsersMonitor &users_monitor)
	: socket(std::move(skt))
	, protocol(socket)
	, server_messages()
	, lobby(matches_monitor, users_monitor, PlayerHandle{ server_messages })
	, receiver(protocol, lobby)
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

ClientHandler::~ClientHandler()
{
	if (!is_dead())
		socket.shutdown(RDWR);
	socket.close();
	// El receiver saca la cola del monitor de la partida al terminar: se lo
	// espera antes de cerrarla para que el GameLoop no lea queues cerradas.
	receiver.stop();
	receiver.join();
	server_messages.close();
	sender.stop();
	sender.join();
}

} // namespace infrastructure::net
