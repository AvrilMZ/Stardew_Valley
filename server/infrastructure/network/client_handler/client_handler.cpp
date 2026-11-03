#include "client_handler.h"

#include <memory>
#include <utility>
#include <iostream>

#include "common/socket.h"
#include "common/queue.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/server_protocol.h"
#include "server/infrastructure/network/clients_monitor.h"

#define RDWR 2

namespace infrastructure::net
{

ClientHandler::ClientHandler(Socket &&skt,
			     Queue<application::ClientRequest> &commands,
			     core::PlayerId client_id,
			     ClientsMonitor &clients_monitor)
	: socket(std::move(skt))
	, protocol(socket)
	, monitor(clients_monitor)
	, server_messages()
	, receiver(protocol, commands, monitor, client_id)
	, sender(protocol, server_messages)
	, client_id(client_id)
{
}

void ClientHandler::start()
{
	monitor.add_client_queue(client_id, server_messages);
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
