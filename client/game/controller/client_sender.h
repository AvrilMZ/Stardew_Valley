#ifndef SENDER_H
#define SENDER_H

#include <memory>

#include "client_protocol.h"
#include "common/queue.h"
#include "common/thread.h"
#include "client/client_protocol.h"

class ClientSender : public Thread {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	ClientProtocol &protocol;
	Queue<std::unique_ptr<ClientMsg> > &commands;

	ClientSender(const ClientSender &) = delete;
	ClientSender &operator=(const ClientSender &) = delete;

    public:
	ClientSender(ClientProtocol &client_protocol,
		     Queue<std::unique_ptr<ClientMsg> > &command_queue);
	void run() override;
};

#endif // SENDER_H
