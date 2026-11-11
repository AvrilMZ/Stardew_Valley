#include "users_monitor.h"

#include <mutex>
#include <string>
#include <unordered_map>

namespace infrastructure::lobby
{

void UsersMonitor::register_connection(const std::string &username)
{
	std::lock_guard<std::mutex> lck(mtx);
	auto user = users.find(username);
	if (user != users.end() && user->second) {
		// El usuario existe pero ya está conectado
		throw UserAlreadyConnected(username);
	}
	users[username] = true;
	// Si username no existe, se crea una nueva entrada automáticamente
}

void UsersMonitor::register_disconnection(const std::string &username)
{
	std::lock_guard<std::mutex> lck(mtx);
	auto user = users.find(username);
	if (user != users.end()) {
		user->second = false;
	}
}

} // namespace infrastructure::lobby
