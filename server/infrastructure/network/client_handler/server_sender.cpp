#include <memory>

#include "common/queue.h"
#include "server_sender.h"
#include "server/infrastructure/network/server_protocol.h"

namespace infrastructure::net
{

ServerSender::ServerSender(ServerProtocol &protocol,
			   Queue<std::shared_ptr<ServerMsg> > &msg_queue)
	: protocol(protocol)
	, server_messages(msg_queue)
{
}

void ServerSender::run()
{
	try {
		while (should_keep_running()) {
			std::shared_ptr<ServerMsg> msg = server_messages.pop();
			protocol.send_message(*msg);
		}
	} catch (...) {
	}
}

} // namespace infrastructure::net
