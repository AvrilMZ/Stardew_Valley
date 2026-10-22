#ifndef STARDEW_VALLEY_GAME_LOOP_H
#define STARDEW_VALLEY_GAME_LOOP_H

#include "common/queue.h"
#include "common/thread.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{
class GameLoop : public Thread {
    private:
	Queue<application::ClientRequest> match_requests;
	ClientsMonitor &monitor;

    public:
	explicit GameLoop(ClientsMonitor &monitor);

	void run() override;

	Queue<application::ClientRequest> &get_requests_queue();
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_LOOP_H
