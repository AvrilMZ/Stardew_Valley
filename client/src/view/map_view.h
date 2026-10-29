#ifndef __MAP_VIEW_H__
#define __MAP_VIEW_H__

#include <SDL2pp/SDL2pp.hh>

#include "render/camera.h"
#include "SDL/texture_manager.h"

// TODO: Estos valores deberían llegar desde el server
inline constexpr int MAP_W_TILES = 32;
inline constexpr int MAP_H_TILES = 32;

// Provisorio
class MapView {
    private:
	SDL2pp::Renderer &renderer;
	TextureManager &textures;

	void draw_tile(int tx, int ty, const Camera &camera);

    public:
	MapView(SDL2pp::Renderer &sdl_renderer,
		TextureManager &texture_manager);

	int width_px() const;
	int height_px() const;

	void draw(const Camera &camera);
};

#endif // __MAP_VIEW_H__
