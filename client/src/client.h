#ifndef CLIENT_H
#define CLIENT_H

#include <memory>

#include "client/src/lobby/game_mode.h"
#include "common/queue.h"
#include "common/socket.h"
#include "net/client_protocol.h"
#include "net/client_sender.h"
#include "net/client_receiver.h"

#include "model/world_state.h"
#include "view/SDL/window_config.h"

class Client {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using ServerMsg = ClientProtocol::ServerMsg;

	bool started = false;
	GameMode mode;
	Socket socket;
	ClientProtocol protocol;

	Queue<std::shared_ptr<ClientMsg> > commands;
	Queue<std::shared_ptr<ServerMsg> > server_messages;

	ClientSender sender;
	ClientReceiver receiver;

	WindowConfig config;
	WorldState world_state;

	void enter_match();

	void process_server_messages();

	Client(const Client &) = delete;
	Client &operator=(const Client &) = delete;

    public:
	Client(const char *hostname, const char *port, const GameMode mode);

	void run();

	~Client();
};

#endif // CLIENT_H
