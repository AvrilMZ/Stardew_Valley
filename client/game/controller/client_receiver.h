#ifndef RECEIVER_H
#define RECEIVER_H

#include <memory>

#include "client_protocol.h"
#include "common/thread.h"
#include "common/queue.h"

class ClientReceiver : public Thread {
    private:
	using ServerMsg = ClientProtocol::ServerMsg;

	ClientProtocol &protocol;
	Queue<std::unique_ptr<ServerMsg> > &server_messages;

	ClientReceiver(const ClientReceiver &) = delete;
	ClientReceiver &operator=(const ClientReceiver &) = delete;

    public:
	ClientReceiver(ClientProtocol &client_protocol,
		       Queue<std::unique_ptr<ServerMsg> > &msg_queue);
	void run() override;
};

#endif // RECEIVER_H
