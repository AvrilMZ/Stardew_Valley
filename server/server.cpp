#include "server.h"

#include <iostream>
#include <string>
#include <utility>

#define QUIT "q"

Server::Server(const char *servname, const domain::config::GameConfig &config,
	       domain::config::GameData loaded_game_data)
	: game_data(std::move(loaded_game_data))
	, items(game_data.items)
	, crops(game_data.crops, items)
	, animals(game_data.animals, items, &config)
	, matches_monitor(config, game_data, items, crops, animals)
	, users_monitor()
	, acceptor(servname, matches_monitor, users_monitor)
{
}

void Server::run()
{
	acceptor.start();
	std::string line;
	do {
		getline(std::cin, line);
	} while (line != QUIT);
}
