#include "client_sender.h"
#include "client_protocol.h"
#include "common/liberror.h"
#include "common/queue.h"
#include "common/protocol/protocol_helpers.h"

ClientSender::ClientSender(ClientProtocol &client_protocol,
			   Queue<std::shared_ptr<ClientMsg> > &request_queue)
	: protocol(client_protocol)
	, requests(request_queue)
{
}

void ClientSender::run()
{
	try {
		while (should_keep_running()) {
			std::shared_ptr<ClientMsg> request = requests.pop();
			protocol.send_message(*request);
		}
	} catch (const ClosedQueue &) {
		// ...
	} catch (const Protocol::ConnectionClosed &) {
		// ...
	} catch (const LibError &) {
		// ...
	}
}
