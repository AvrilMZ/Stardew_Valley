#include "z_renderer.h"

#include <algorithm>

bool ZRenderer::is_behind(const RenderItem &a, const RenderItem &b) const
{
	return a.sort_y < b.sort_y;
}

ZRenderer::ZRenderer(SDL2pp::Renderer &sdl_renderer,
		     TextureManager &texture_manager)
	: renderer(sdl_renderer)
	, textures(texture_manager)
{
}

void ZRenderer::draw(const RenderItem &item, const Camera &camera)
{
	for (const DrawCommand &cmd : item.commands) {
		if (!camera.is_visible(cmd.dst))
			continue;

		int flip = cmd.flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
		renderer.Copy(textures.get(cmd.texture), cmd.src,
			      camera.to_screen(cmd.dst), 0.0, SDL2pp::NullOpt,
			      flip);
	}
}

void ZRenderer::render_in_z_order(std::vector<RenderItem> &items,
				  const Camera &camera)
{
	std::sort(items.begin(), items.end(),
		  [this](const RenderItem &a, const RenderItem &b) {
			  return is_behind(a, b);
		  });

	for (const RenderItem &item : items)
		draw(item, camera);
}
