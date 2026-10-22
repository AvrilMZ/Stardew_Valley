#include "client.h"

#include <cstdint>

#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "controller/game_controller.h"
#include "controller/commands.h"
#include "view/world_view.h"

void Client::run()
{
	WorldView world_view(config);
	ConstantRateLoop loop(FPS);
	uint64_t it = 1;
	bool exit = false;

	Queue<MoveCommand> command_queue; // Mel :D
	GameController controller(command_queue);

	while (not exit) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) { // se moverá a handle_events();
			if (!controller.handle_event(event))
				exit = true;
		}

		// update(); --> actualizar el estado que llega por snapshot.
		world_view.render(it, true);
		it = loop.sleep_until_next_frame();
	}
}
