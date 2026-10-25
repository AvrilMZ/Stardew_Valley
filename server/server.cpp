#include "server.h"

#include <iostream>
#include <string>

#include "server/infrastructure/network/acceptor.h"

#define QUIT "q"

Server::Server(const char *servname, const domain::config::GameConfig &config)
	: monitor()
	, world()
	, loop(monitor, world, config.game.tick_rate)
	, acceptor(servname, monitor, loop.get_requests_queue())
{
}

void Server::run()
{
	loop.start();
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
	loop.stop();
	loop.join();
}
