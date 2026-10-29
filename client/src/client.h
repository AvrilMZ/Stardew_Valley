#ifndef CLIENT_H
#define CLIENT_H

#include <memory>

#include "common/queue.h"
#include "common/socket.h"
#include "controller/net/client_protocol.h"
#include "controller/net/client_sender.h"
#include "controller/net/client_receiver.h"

#include "model/world_state.h"
#include "view/SDL/window_config.h"

class Client {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using ServerMsg = ClientProtocol::ServerMsg;

	Socket socket;
	ClientProtocol protocol;

	Queue<std::shared_ptr<ClientMsg> > commands;
	Queue<std::shared_ptr<ServerMsg> > server_messages;

	ClientSender sender;
	ClientReceiver receiver;

	WindowConfig config;
	WorldState world_state;

	void process_server_messages();

	Client(const Client &) = delete;
	Client &operator=(const Client &) = delete;

    public:
	Client(const char *hostname, const char *port);

	void run();

	~Client();
};

#endif // CLIENT_H
