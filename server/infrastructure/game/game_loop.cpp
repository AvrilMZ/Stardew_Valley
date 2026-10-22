//
// Created by avril on 15/10/26.
//
#include "game_loop.h"

namespace infrastructure::game
{
GameLoop::GameLoop(const domain::world::World &world, const uint32_t tick_rate)
	: loop_(tick_rate)
	, world_(world)
{
}

void GameLoop::run()
{
	while (should_keep_running()) {
		loop_.sleep_and_calc_next_it();
	}
}
} // namespace infrastructure::game

#include "game_loop.h"
