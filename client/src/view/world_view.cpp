#include "world_view.h"

static Uint32 window_flags(const WindowConfig &config)
{
	Uint32 flags = SDL_WINDOW_RESIZABLE;
	if (config.fullscreen)
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	return flags;
}

WorldView::WorldView(const WindowConfig &config)
	: sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
	, window(config.title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		 config.width, config.height, window_flags(config))
	, renderer(window, -1, SDL_RENDERER_ACCELERATED)
{
}

void WorldView::set_fullscreen(bool on)
{
	window.SetFullscreen(on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

void WorldView::render()
{
	renderer.SetDrawColor(0, 0, 0, 255);
	renderer.Clear();

	renderer.Present();
}
