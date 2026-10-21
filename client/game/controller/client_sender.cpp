#include <liberror.h>

#include "client_sender.h"
#include "client_protocol.h"
#include "common/queue.h"
#include "common/protocol/protocol_helpers.h"

ClientSender::ClientSender(ClientProtocol &client_protocol,
			   Queue<std::unique_ptr<ClientMsg> > &command_queue)
	: protocol(client_protocol)
	, commands(command_queue)
{
}

void ClientSender::run()
{
	try {
		while (should_keep_running()) {
			std::unique_ptr<ClientMsg> cmd = commands.pop();
			protocol.send_message(*cmd);
		}
	} catch (const ClosedQueue &) {
		// ...
	} catch (const Protocol::ConnectionClosed &) {
		// ...
	} catch (const LibError &) {
		// ...
	}
}
