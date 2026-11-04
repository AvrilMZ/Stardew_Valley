#ifndef SERVER_H
#define SERVER_H

#include "server/application/item/item_registry.h"
#include "server/infrastructure/game/match.h"
#include "server/infrastructure/network/acceptor.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

class Server {
    private:
	domain::config::GameData game_data;
	application::item::ItemRegistry items;
	infrastructure::game::Match
		match; // TODO: sacar cuando haya monitor de partidas
	infrastructure::net::Acceptor acceptor;

    public:
	Server(const char *servname, const domain::config::GameConfig &config,
	       domain::config::GameData loaded_game_data);
	~Server();

	void run();
};

#endif // SERVER_H
