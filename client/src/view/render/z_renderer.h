#ifndef __Z_RENDERER_H__
#define __Z_RENDERER_H__

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "camera.h"
#include "render_item.h"
#include "../SDL/texture_manager.h"

// Draws the items of a frame back to front.
// Skips what the camera can not see.
class ZRenderer {
    private:
	SDL2pp::Renderer &renderer;
	TextureManager &textures;

	bool is_behind(const RenderItem &a, const RenderItem &b) const;
	void draw(const RenderItem &item, const Camera &camera);

    public:
	ZRenderer(SDL2pp::Renderer &sdl_renderer,
		  TextureManager &texture_manager);

	// Painter's algorithm.
	void render_in_z_order(std::vector<RenderItem> &items,
			       const Camera &camera);
};

#endif // __Z_RENDERER_H__
