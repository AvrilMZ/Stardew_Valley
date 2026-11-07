#ifndef SERVER_H
#define SERVER_H

#include "server/application/item/item_registry.h"
#include "server/infrastructure/game/matches_monitor.h"
#include "server/infrastructure/network/acceptor.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

class Server {
    private:
	domain::config::GameData game_data;
	application::item::ItemRegistry items;
	infrastructure::game::MatchesMonitor matches_monitor;
	infrastructure::net::Acceptor acceptor;

    public:
	Server(const char *servname, const domain::config::GameConfig &config,
	       domain::config::GameData loaded_game_data);

	void run();
};

#endif // SERVER_H
