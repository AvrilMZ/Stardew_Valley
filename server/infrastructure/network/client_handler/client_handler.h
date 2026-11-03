#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <memory>

#include "server_receiver.h"
#include "server_sender.h"
#include "common/queue.h"
#include "common/socket.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/server_protocol.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::net
{

class ClientHandler {
    public:
	using ServerMsg = ServerProtocol::ServerMsg;

    private:
	Socket socket;
	ServerProtocol protocol;
	ClientsMonitor &monitor;
	Queue<std::shared_ptr<ServerMsg> > server_messages;
	ServerReceiver receiver;
	ServerSender sender;
	core::PlayerId client_id;

    public:
	ClientHandler(Socket &&skt,
		      Queue<application::ClientRequest> &match_requests,
		      core::PlayerId client_id,
		      ClientsMonitor &clients_monitor);
	void start();
	bool is_dead() const;
	core::PlayerId get_client_id() const;

	~ClientHandler();

	ClientHandler(const ClientHandler &) = delete;
	ClientHandler &operator=(const ClientHandler &) = delete;
};

} // namespace infrastructure::net

#endif // CLIENT_HANDLER_H
