#include "game_window.h"

#include <SDL2/SDL_image.h>

GameWindow::GameWindow(const WindowConfig &config)
	: sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
	, image(IMG_INIT_PNG)
	, sdlmixer()
	, mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS,
		2048)
	, window(config.title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		 config.width, config.height, window_flags(config))
	, renderer(window, -1, SDL_RENDERER_ACCELERATED)
	, textures(renderer)
	, canvas(renderer)
{
	// MIX_DEFAULT_CHANNELS = 8: need more so they don't fill up
	mixer.AllocateChannels(32);
}

void GameWindow::show()
{
	window.Show();
}

void GameWindow::hide()
{
	window.Hide();
}

// Called while the window is being built.
uint32_t GameWindow::window_flags(const WindowConfig &config) const
{
	uint32_t flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
	if (config.fullscreen) {
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	}
	return flags;
}

void GameWindow::set_fullscreen(bool on)
{
	window.SetFullscreen(on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

Canvas &GameWindow::get_canvas()
{
	return canvas;
}

TextureManager &GameWindow::get_textures()
{
	return textures;
}

FontManager &GameWindow::get_fonts()
{
	return fonts;
}

SDL2pp::Mixer &GameWindow::get_mixer()
{
	return mixer;
}
