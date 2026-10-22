//
// Created by avril on 15/10/26.
//

#ifndef STARDEW_VALLEY_GAME_LOOP_H
#define STARDEW_VALLEY_GAME_LOOP_H

#include "common/queue.h"
#include "common/constant_rate_loop.h"
#include "common/thread.h"
#include "common/constant_rate_loop.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/domain/world/world.h"

namespace infrastructure::game
{
class GameLoop : public Thread {
    private:
	Queue<application::ClientRequest> match_requests;
	ClientsMonitor &monitor;
	ConstantRateLoop loop_;
	const domain::world::World &world_;

    public:
	GameLoop(ClientsMonitor &monitor, const domain::world::World &world,
		 uint32_t tick_rate);

	void run() override;

	Queue<application::ClientRequest> &get_requests_queue();
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_LOOP_H
