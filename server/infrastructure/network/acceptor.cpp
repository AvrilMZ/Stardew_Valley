#include "acceptor.h"

#include <string>
#include <utility>

#include "common/queue.h"
#include "common/socket.h"
#include "server/application/client_request.h"

#define RDWR 2

namespace infrastructure::net
{

Acceptor::Acceptor(const std::string &servname, MatchesMonitor &matches_monitor,
		   UsersMonitor &users_monitor)
	: socket_acceptor(servname.c_str())
	, matches_monitor(matches_monitor)
	, users_monitor(users_monitor)
{
}

void Acceptor::run()
{
	try {
		while (should_keep_running()) {
			reap();
			Socket peer = socket_acceptor.accept();
			const core::PlayerId client_id = next_id;
			clients.emplace_back(std::move(peer), client_id,
					     matches_monitor, users_monitor);
			ClientHandler &new_client = clients.back();
			new_client.start();
			++next_id;
		}
	} catch (...) {
	}
}

void Acceptor::reap()
{
	for (auto client = clients.begin(); client != clients.end();) {
		if (client->is_dead()) {
			client = clients.erase(client);
		} else {
			client++;
		}
	}
}

void Acceptor::stop()
{
	// Se hace un override al stop() porque resulta necesario
	// cerrar el socket primero para luego poder hacer el join.
	socket_acceptor.shutdown(RDWR); // TODO: VER CONSTANTES
	socket_acceptor.close();
	Thread::stop(); // _keep_running = false
}

Acceptor::~Acceptor()
{
	Acceptor::stop();
	Acceptor::join();
	clients.clear(); // se llama el destructor de cada ClientHandler
}

} // namespace infrastructure::net
