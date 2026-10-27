#include "acceptor.h"

#include <string>
#include <utility>

#include "common/constants.h"
#include "common/queue.h"
#include "common/socket.h"
#include "server/application/client_request.h"

Acceptor::Acceptor(const std::string &servname, ClientsMonitor &m,
		   Queue<application::ClientRequest> &queue)
	: socket_acceptor(servname.c_str())
	, monitor(m)
	, match_requests(queue)
{
}

void Acceptor::run()
{
	try {
		while (should_keep_running()) {
			reap();
			Socket peer = socket_acceptor.accept();
			const core::PlayerId client_id = next_id;
			clients.emplace_back(std::move(peer), match_requests,
					     client_id, monitor);
			ClientHandler &new_client = clients.back();
			match_requests.push(application::ClientRequest{
				application::ClientRequest::Type::Connected,
				client_id, nullptr });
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
	socket_acceptor.shutdown(2); // VER CONSTANTES
	socket_acceptor.close();
	Thread::stop(); // _keep_running = false
}

Acceptor::~Acceptor()
{
	clients.clear(); // se llama el destructor de cada ClientHandler
}
