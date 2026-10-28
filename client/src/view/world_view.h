#ifndef __WORLD_VIEW_H__
#define __WORLD_VIEW_H__

#include <SDL2pp/SDL2pp.hh>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL.h>
#include <cstdint>
#include <vector>

#include "client/src/model/world_state.h"
#include "SDL/texture_manager.h"
#include "SDL/window_config.h"

#include "player_view.h"
#include "render/camera.h"
#include "render/z_renderer.h"

class WorldView {
    private:
	SDL2pp::SDL sdl;
	SDL2pp::SDLImage image;
	SDL2pp::Window window;
	SDL2pp::Renderer renderer;

	TextureManager texture_manager;
	ZRenderer z_renderer;
	Camera camera;
	PlayerView player_view;

	void follow_local_player(const WorldState &state);

	WorldView(const WorldView &) = delete;
	WorldView &operator=(const WorldView &) = delete;

    public:
	explicit WorldView(const WindowConfig &config);

	void set_fullscreen(bool on);
	void render(const WorldState &state, uint64_t it);

	~WorldView() = default;
};

#endif //__WORLD_VIEW_H__
