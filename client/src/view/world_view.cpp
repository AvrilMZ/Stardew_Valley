#include "world_view.h"

#define WINDOW_TITLE "Stardew Valley"

WorldView::WorldView()
	: sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
	, window(WINDOW_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		 960, 640, SDL_WINDOW_RESIZABLE)
	, renderer(window, -1, SDL_RENDERER_ACCELERATED)
{
}

void WorldView::render()
{
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	renderer.Clear();

	renderer.Present();
}
