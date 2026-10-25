#include <cstdint>
#include <memory>
#include <utility>

#include "common/queue.h"
#include "server_receiver.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/server_protocol.h"
#include "server/infrastructure/network/clients_monitor.h"

ServerReceiver::ServerReceiver(ServerProtocol &protocol,
			       Queue<application::ClientRequest> &queue,
			       ClientsMonitor &clients_monitor,
			       uint16_t client_id)
	: protocol(protocol)
	, match_requests(queue)
	, monitor(clients_monitor)
	, client_id(client_id)
{
}

void ServerReceiver::run()
{
	try {
		while (should_keep_running()) {
			std::unique_ptr<ClientMsg> msg =
				protocol.recv_message();
			match_requests.push(application::ClientRequest{
				client_id, std::move(msg) });
		}
	} catch (...) {
	}
	// crear un mensaje para anunciar la desconexión (faltaría implementar un nuevo tipo de mensaje)
	try {
	} catch (ClosedQueue &) {
	} // El server se cerró
	monitor.remove_client_queue(client_id);
}
