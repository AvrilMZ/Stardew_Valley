#ifndef __MAP_VIEW_H__
#define __MAP_VIEW_H__

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/render/camera.h"
#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"

// TODO: Estos valores deberían llegar desde el server
inline constexpr int MAP_W_TILES = 32;
inline constexpr int MAP_H_TILES = 32;

// Draws the world map, including ground tiles and overlays.
class MapView {
    private:
	SDL2pp::Renderer &renderer;
	Sprite grass;

	void draw_tile(int tx, int ty, const Camera &camera);

	MapView(const MapView &) = delete;
	MapView &operator=(const MapView &) = delete;

    public:
	MapView(SDL2pp::Renderer &sdl_renderer, SpriteFactory &sprites);

	int width_px() const;
	int height_px() const;

	void draw(const Camera &camera);
};

#endif // __MAP_VIEW_H__
