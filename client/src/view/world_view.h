#ifndef __WORLD_VIEW_H__
#define __WORLD_VIEW_H__

#include <SDL2pp/SDL2pp.hh>
#include <SDL2/SDL.h>

#include "SDL/texture_manager.h"
#include "SDL/window_config.h"

class WorldView {
    private:
	WorldView(const WorldView &) = delete;
	WorldView &operator=(const WorldView &) = delete;

	SDL2pp::SDL sdl;
	SDL2pp::SDLImage image;
	SDL2pp::Window window;
	SDL2pp::Renderer renderer;

	TextureManager texture_manager;

    public:
	explicit WorldView(const WindowConfig &config);

	void set_fullscreen(bool on);
	void render();

	~WorldView() = default;
};

#endif //__WORLD_VIEW_H__
