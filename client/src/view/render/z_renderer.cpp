#include "z_renderer.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace
{
// Color mod that leaves the texture as it is.
constexpr uint8_t NO_TINT = 255;
} // namespace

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
	SDL2pp::Texture &texture = item.sprite.texture.get();
	// The texture is shared by every sprite of its sheet: put it back after.
	if (item.tint.has_value()) {
		const SDL2pp::Color &tint = item.tint.value();
		texture.SetColorMod(tint.GetRed(), tint.GetGreen(),
				    tint.GetBlue());
	}
	renderer.Copy(texture, item.sprite.src, camera.to_screen(item.dst),
		      item.angle, SDL2pp::NullOpt, flip);
	if (item.tint.has_value())
		texture.SetColorMod(NO_TINT, NO_TINT, NO_TINT);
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
