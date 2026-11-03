#include <memory>
#include <utility>

#include "common/queue.h"
#include "server_receiver.h"
#include "server/core/types.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/server_protocol.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::net
{

ServerReceiver::ServerReceiver(ServerProtocol &protocol,
			       Queue<application::ClientRequest> &queue,
			       ClientsMonitor &clients_monitor,
			       core::PlayerId client_id)
	: protocol(protocol)
	, match_requests(queue)
	, monitor(clients_monitor)
	, client_id(client_id)
{
}

void ServerReceiver::run()
{
	try {
		match_requests.push(application::ClientRequest{
			application::ClientRequest::Type::Connected, client_id,
			nullptr });

		while (should_keep_running()) {
			std::unique_ptr<ClientMsg> msg =
				protocol.recv_message();
			match_requests.push(application::ClientRequest{
				application::ClientRequest::Type::Message,
				client_id, std::move(msg) });
		}
	} catch (...) {
	}
	try {
		match_requests.push(application::ClientRequest{
			application::ClientRequest::Type::Disconnected,
			client_id, nullptr });
	} catch (const ClosedQueue &) {
	} // El server se cerró
	monitor.remove_client_queue(client_id);
}

} // namespace infrastructure::net
