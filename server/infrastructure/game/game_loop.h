//
// Created by avril on 15/10/26.
//

#ifndef STARDEW_VALLEY_GAME_LOOP_H
#define STARDEW_VALLEY_GAME_LOOP_H
#include "common/constant_rate_loop.h"
#include "common/thread.h"
#include "server/domain/world/world.h"

namespace infrastructure::game
{
class GameLoop : public Thread {
    public:
	GameLoop(const domain::world::World &world,
		 uint32_t tick_rate);

	void run() override;

    private:
	ConstantRateLoop loop_;
	const domain::world::World& world_;
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_LOOP_H
