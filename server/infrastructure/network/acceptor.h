#ifndef ACCEPTOR_H
#define ACCEPTOR_H

#include <list>
#include <string>

#include "common/socket.h"
#include "common/thread.h"

#include "server/infrastructure/game/matches_monitor.h"
#include "server/infrastructure/lobby/users_monitor.h"
#include "server/infrastructure/network/client_handler/client_handler.h"

namespace infrastructure::net
{
class Acceptor : public Thread {
    private:
	using MatchesMonitor = infrastructure::game::MatchesMonitor;
	using UsersMonitor = infrastructure::lobby::UsersMonitor;

	Socket socket_acceptor;
	MatchesMonitor &matches_monitor;
	UsersMonitor &users_monitor;
	std::list<ClientHandler> clients;
	core::PlayerId next_id = core::PlayerId{ 0 };

	void reap();

    public:
	Acceptor(const std::string &servname, MatchesMonitor &matches_monitor,
		 UsersMonitor &users_monitor);

	void run() override;

	void stop() override;

	~Acceptor();
};

} // namespace infrastructure::net

#endif // ACCEPTOR_H
