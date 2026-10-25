#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>
#include <memory>

#include "common/queue.h"
#include "common/thread.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/network/server_protocol.h"

class ServerReceiver : public Thread {
    private:
	using ClientMsg = ServerProtocol::ClientMsg;

	ServerProtocol &protocol;
	Queue<application::ClientRequest> &match_requests;
	ClientsMonitor &monitor;
	uint16_t client_id;

    public:
	ServerReceiver(ServerProtocol &protocol,
		       Queue<application::ClientRequest> &queue,
		       ClientsMonitor &clients_monitor, uint16_t client_id);
	void run() override;
};

#endif // SERVER_RECEIVER_H
