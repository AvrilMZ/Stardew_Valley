#ifndef CLIENT_H
#define CLIENT_H

#include <memory>
#include <functional>

#include "common/queue.h"
#include "common/socket.h"
#include "net/client_protocol.h"
#include "net/client_sender.h"
#include "net/client_receiver.h"
#include "net/lobby_handler.h"
#include "controller/handler/smessage_handler.h"

#include "model/world_state.h"
#include "view/SDL/window_config.h"

class WorldView;
class GameController;

class Client {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using ServerMsg = ClientProtocol::ServerMsg;

	bool started = false;
	Socket socket;
	ClientProtocol protocol;

	Queue<std::shared_ptr<ClientMsg> > commands;
	Queue<std::shared_ptr<ServerMsg> > server_messages;

	ClientSender sender;
	ClientReceiver receiver;

	LobbyHandler lobby_handler;
	WindowConfig config;
	WorldState world_state;
	SmessageHandler smessage_handler;

	void start_threads();
	void update_state_from_server(WorldView &world_view);
	void game_loop(WorldView &world_view, GameController &controller);

	Client(const Client &) = delete;
	Client &operator=(const Client &) = delete;

    public:
	Client(const char *hostname, const char *port);

	void run(std::function<void()> on_ready = nullptr);

	LobbyHandler &get_lobby_handler();

	~Client();
};

#endif // CLIENT_H
