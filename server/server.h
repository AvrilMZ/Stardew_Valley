#ifndef SERVER_H
#define SERVER_H

#include "server/application/farming/crop_registry.h"
#include "server/application/animal/animal_registry.h"
#include "server/application/item/item_registry.h"
#include "server/infrastructure/game/matches_monitor.h"
#include "server/infrastructure/lobby/users_monitor.h"
#include "server/infrastructure/network/acceptor.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

class Server {
    private:
	domain::config::GameData game_data;
	application::item::ItemRegistry items;
	application::farming::CropRegistry crops;
	application::animal::AnimalRegistry animals;
	infrastructure::game::MatchesMonitor matches_monitor;
	infrastructure::lobby::UsersMonitor users_monitor;
	infrastructure::net::Acceptor acceptor;

    public:
	Server(const char *servname, const domain::config::GameConfig &config,
	       domain::config::GameData loaded_game_data);

	void run();

	Server(const Server &) = delete;
	Server &operator=(const Server &) = delete;
};

#endif // SERVER_H
