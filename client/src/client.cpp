#include "client.h"
#include "view/world_view.h"

void Client::run()
{
	WorldView world_view(config);

	bool exit = false;

	while (not exit) {
		// ConstantRateLoop CRL(FPS);

		SDL_Event event;
		while (SDL_PollEvent(&event)) { // handle_events();
			if (event.type == SDL_QUIT)
				exit = true;
		}

		// update();
		world_view.render();

		SDL_Delay(1); // se va cuando haya CRL
	}
}
