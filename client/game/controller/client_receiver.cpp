#include <memory>
#include <utility>

#include "client_receiver.h"

#include "client_protocol.h"
#include "common/thread.h"
#include "common/queue.h"

ClientReceiver::ClientReceiver(ClientProtocol &client_protocol,
			       Queue<std::unique_ptr<ServerMsg> > &msg_queue)
	: protocol(client_protocol)
	, server_messages(msg_queue)
{
}

void ClientReceiver::run()
{
	try {
		while (should_keep_running()) {
			std::unique_ptr<ServerMsg> msg =
				protocol.recv_message();
			server_messages.push(std::move(msg));
		}
	} catch (...) {
	}
}
