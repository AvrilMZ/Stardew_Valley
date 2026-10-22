#ifndef CLIENT_SENDER_H
#define CLIENT_SENDER_H

#include <memory>

#include "common/queue.h"
#include "common/thread.h"
#include "client/client_protocol.h"

class ClientSender : public Thread {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	ClientProtocol &protocol;
	Queue<std::shared_ptr<ClientMsg> > &requests;

	ClientSender(const ClientSender &) = delete;
	ClientSender &operator=(const ClientSender &) = delete;

    public:
	ClientSender(ClientProtocol &client_protocol,
		     Queue<std::shared_ptr<ClientMsg> > &request_queue);
	void run() override;
};

#endif // CLIENT_SENDER_H
