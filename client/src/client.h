#ifndef CLIENT_H
#define CLIENT_H

#include <memory>

#include "common/queue.h"
#include "common/socket.h"
#include "net/client_protocol.h"
#include "net/client_sender.h"
#include "net/client_receiver.h"
#include "net/lobby_handler.h"
#include "controller/handler/smessage_handler.h"
#include "sound/sound_manager.h"

#include "model/world_state.h"
#include "view/SDL/game_window.h"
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
	GameWindow window;
	SoundManager sounds;
	SmessageHandler smessage_handler;

	void start_threads();
	void update_state_from_server(WorldView &world_view);
	void game_loop(WorldView &world_view, GameController &controller);

	Client(const Client &) = delete;
	Client &operator=(const Client &) = delete;

    public:
	Client(const char *hostname, const char *port);

	void run();

	bool lost_connection() const;

	LobbyHandler &get_lobby_handler();

	~Client();
};

#endif // CLIENT_H
