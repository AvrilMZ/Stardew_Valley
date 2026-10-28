#ifndef SERVER_H
#define SERVER_H

#include <memory>
#include <string>

#include "server/application/player/player_manager.h"
#include "server/infrastructure/game/game_loop.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/network/acceptor.h"
#include "server/domain/world/world.h"
#include "server/domain/config/game_config.h"

class Server {
    private:
	using GameLoop = infrastructure::game::GameLoop;

	ClientsMonitor monitor;
	domain::world::World world;
	application::player::PlayerManager players;
	GameLoop loop;
	Acceptor acceptor;

	void setup_world();

    public:
	Server(const char *servname, const domain::config::GameConfig &config);
	~Server();

	void run();
};

#endif // SERVER_H
