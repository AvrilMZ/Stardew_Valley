#ifndef __GAME_WINDOW_H__
#define __GAME_WINDOW_H__

#include <cstdint>
#include <SDL2pp/SDL2pp.hh>

#include "canvas.h"
#include "font_manager.h"
#include "texture_manager.h"
#include "window_config.h"

// Owns every SDL resource and creates the window.
class GameWindow {
    private:
	SDL2pp::SDL sdl;
	SDL2pp::SDLImage image;
	SDL2pp::SDLTTF ttf;
	SDL2pp::SDLMixer sdlmixer;
	SDL2pp::Mixer mixer;
	SDL2pp::Window window;
	SDL2pp::Renderer renderer;

	TextureManager textures;
	FontManager fonts;
	Canvas canvas;

	uint32_t window_flags(const WindowConfig &config) const;

	GameWindow(const GameWindow &) = delete;
	GameWindow &operator=(const GameWindow &) = delete;

    public:
	explicit GameWindow(const WindowConfig &config);

	void set_fullscreen(bool on);
	// Shown when the match starts, not while the lobby is open.
	void show();
	void hide();

	Canvas &get_canvas();
	TextureManager &get_textures();
	FontManager &get_fonts();
	SDL2pp::Mixer &get_mixer();

	~GameWindow() = default;
};

#endif // __GAME_WINDOW_H__
