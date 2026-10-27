//
// Created by avril on 15/10/26.
//

#ifndef STARDEW_VALLEY_GAME_LOOP_H
#define STARDEW_VALLEY_GAME_LOOP_H

#include "common/queue.h"
#include "common/constant_rate_loop.h"
#include "common/thread.h"
#include "server/application/client_request.h"
#include "server/application/ports/i_player_manager.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"

#include <chrono>
#include <cstdint>

namespace infrastructure::game
{
class GameLoop : public Thread {
    private:
	ClientsMonitor &monitor;
	Queue<application::ClientRequest> match_requests;
	ConstantRateLoop loop_;
	std::chrono::duration<double> frame_time_;
	domain::world::World &world_;
	application::ports::IPlayerManager &players_;
	CommandHandler command_handler_;

	void process_requests();

    public:
	GameLoop(ClientsMonitor &monitor, domain::world::World &world,
		 application::ports::IPlayerManager &players,
		 uint32_t tick_rate);

	void run() override;

	Queue<application::ClientRequest> &get_requests_queue();
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_LOOP_H
