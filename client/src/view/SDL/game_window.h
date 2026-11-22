#ifndef __GAME_WINDOW_H__
#define __GAME_WINDOW_H__

#include <cstdint>
#include <SDL2pp/SDL2pp.hh>

#include "canvas.h"
#include "texture_manager.h"
#include "window_config.h"

// Owns every SDL resource and creates the window.
class GameWindow {
    private:
	SDL2pp::SDL sdl;
	SDL2pp::SDLImage image;
	SDL2pp::SDLTTF ttf;
	SDL2pp::Window window;
	SDL2pp::Renderer renderer;

	TextureManager textures;
	Canvas canvas;

	uint32_t window_flags(const WindowConfig &config) const;

	GameWindow(const GameWindow &) = delete;
	GameWindow &operator=(const GameWindow &) = delete;

    public:
	explicit GameWindow(const WindowConfig &config);

	void set_fullscreen(bool on);

	Canvas &get_canvas();
	SDL2pp::Renderer &get_renderer();
	TextureManager &get_textures();

	~GameWindow() = default;
};

#endif // __GAME_WINDOW_H__
