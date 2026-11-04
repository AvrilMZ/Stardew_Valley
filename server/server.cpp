#include "server.h"

#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "server/infrastructure/network/acceptor.h"

#define QUIT "q"

Server::Server(const char *servname, const domain::config::GameConfig &config,
	       domain::config::GameData loaded_game_data)
	: game_data(std::move(loaded_game_data))
	, items(game_data.items)
	, match(config, game_data, items)
	, acceptor(servname, match.get_clients_monitor(),
		   match.get_requests_queue())
{
}

void Server::run()
{
	match.start();
	acceptor.start();
	std::string line;
	do {
		getline(std::cin, line);
	} while (line != QUIT);
}

Server::~Server()
{
	acceptor.stop();
	acceptor.join();
}
