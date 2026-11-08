#ifndef SERVER_H
#define SERVER_H

#include <memory>
#include <string>

#include "server/application/farming/crop_registry.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/infrastructure/game/game_loop.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/network/acceptor.h"
#include "server/domain/world/world.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

class Server {
    private:
	using GameLoop = infrastructure::game::GameLoop;

	ClientsMonitor monitor;
	domain::world::World world;
	domain::config::GameData game_data;
	application::item::ItemRegistry items;
	application::farming::CropRegistry crops;
	application::player::PlayerInitializer initializer;
	application::player::PlayerManager players;
	GameLoop loop;
	Acceptor acceptor;

	void setup_world();

    public:
	Server(const char *servname, const domain::config::GameConfig &config,
	       domain::config::GameData loaded_game_data);
	~Server();

	void run();

	Server(const Server &) = delete;
	Server &operator=(const Server &) = delete;
};

#endif // SERVER_H
