#ifndef SERVER_H
#define SERVER_H

#include <memory>
#include <string>

#include "server/infrastructure/game/game_loop.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/network/acceptor.h"

class Server {
    private:
	using GameLoop = infrastructure::game::GameLoop;

	ClientsMonitor monitor;
	GameLoop loop;
	Acceptor acceptor;

    public:
	explicit Server(const char *servname);
	~Server();

	void run();
};

#endif // SERVER_H
