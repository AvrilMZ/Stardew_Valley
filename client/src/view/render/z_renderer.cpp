#include "z_renderer.h"

#include <algorithm>
#include <cstddef>
#include <utility>

ZRenderer::ZRenderer(SDL2pp::Renderer &sdl_renderer)
	: renderer(sdl_renderer)
{
}

void ZRenderer::set_statics(std::vector<Drawable> items)
{
	statics = std::move(items);
	std::stable_sort(statics.begin(), statics.end());
}

void ZRenderer::draw(const Drawable &item, const Camera &camera)
{
	if (!camera.is_visible(item.dst))
		return;

	SDL_RendererFlip flip = item.flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
	renderer.Copy(item.sprite.texture.get(), item.sprite.src,
		      camera.to_screen(item.dst), item.angle, SDL2pp::NullOpt,
		      flip);
}

std::size_t ZRenderer::draw_moving_behind(const std::vector<Drawable> &moving,
					  std::size_t next,
					  const Drawable &limit,
					  const Camera &camera)
{
	while (next < moving.size() && moving[next] < limit)
		draw(moving[next++], camera);
	return next;
}

void ZRenderer::draw_remaining(const std::vector<Drawable> &moving,
			       std::size_t next, const Camera &camera)
{
	for (; next < moving.size(); ++next)
		draw(moving[next], camera);
}

void ZRenderer::render_in_z_order(std::vector<Drawable> &moving,
				  const Camera &camera)
{
	std::stable_sort(moving.begin(), moving.end());

	std::size_t next = 0;
	for (const Drawable &s : statics) {
		next = draw_moving_behind(moving, next, s, camera);
		draw(s, camera);
	}
	draw_remaining(moving, next, camera);
}
