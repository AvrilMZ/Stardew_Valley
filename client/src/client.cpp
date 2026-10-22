#include "client.h"

#include <cstdint>

#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "view/world_view.h"

void Client::run()
{
	WorldView world_view(config);
	ConstantRateLoop loop(FPS);
	// uint64_t it = 1;
	bool exit = false;

	while (not exit) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) { // handle_events();
			if (event.type == SDL_QUIT)
				exit = true;
		}

		// update(); --> actualizar el estado que llega por snapshot.
		world_view.render(); // agregar it como parametro.
		// it = loop.sleep_until_next_frame();
	}
}
