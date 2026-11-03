#ifndef SERVER_SENDER_H
#define SERVER_SENDER_H

#include <memory>

#include "common/queue.h"
#include "common/thread.h"
#include "common/protocol/server/message/message.h"

#include "../server_protocol.h"

namespace infrastructure::net
{

class ServerSender : public Thread {
    private:
	using ServerMsg = ServerProtocol::ServerMsg;

	ServerProtocol &protocol;
	Queue<std::shared_ptr<ServerMsg> > &server_messages;

    public:
	ServerSender(ServerProtocol &protocol,
		     Queue<std::shared_ptr<ServerMsg> > &msg_queue);
	void run() override;
};

} // namespace infrastructure::net

#endif // SERVER_SENDER_H
