#ifndef ACCEPTOR_H
#define ACCEPTOR_H

#include <list>
#include <string>

#include "common/queue.h"
#include "common/socket.h"
#include "common/thread.h"

#include "server/application/client_request.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/network/server_protocol.h"
#include "server/infrastructure/network/client_handler/client_handler.h"

namespace infrastructure::net
{
class Acceptor : public Thread {
    private:
	Socket socket_acceptor;
	ClientsMonitor &monitor;
	Queue<application::ClientRequest> &match_requests;
	std::list<ClientHandler> clients;
	core::PlayerId next_id = core::PlayerId{ 0 };

	void reap();

    public:
	Acceptor(const std::string &servname, ClientsMonitor &m,
		 Queue<application::ClientRequest> &queue);

	void run() override;

	void stop() override;

	~Acceptor();
};

} // namespace infrastructure::net

#endif // ACCEPTOR_H
