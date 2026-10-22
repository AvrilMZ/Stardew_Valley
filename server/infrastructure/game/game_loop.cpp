#include "game_loop.h"

#include "server/application/client_request.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/infrastructure/network/server_protocol.h"

namespace infrastructure::game
{
GameLoop::GameLoop(ClientsMonitor &monitor, const domain::world::World &world, const uint32_t tick_rate)
	: match_requests()
	, monitor(monitor)
	, loop_(tick_rate)
	, world_(world)
{
}

void GameLoop::run()
{
	while (should_keep_running()) {
		application::ClientRequest request;
		while (match_requests.try_pop(request)) {
			// BORRAR DESPUÉS ESTE BLOQUE !!!!!! Es de prueba
			std::cout << "Llegó opcode "
				  << int(request.msg->get_opcode()) << " de "
				  << request.player_id << std::endl;
			std::this_thread::sleep_for(
				std::chrono::milliseconds(33));
		}
	}
}

Queue<application::ClientRequest> &GameLoop::get_requests_queue()
{
	return match_requests;
}

} // namespace infrastructure::game
