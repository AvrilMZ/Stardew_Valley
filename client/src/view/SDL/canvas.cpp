#include "canvas.h"

#include <string>

Canvas::Canvas(SDL2pp::Renderer &renderer)
	: renderer(renderer)
{
	// so fill() can make transparent colors.
	renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
}

SDL_RendererFlip Canvas::flip_of(const Drawable &item) const
{
	int flags = SDL_FLIP_NONE;
	if (item.flip) {
		flags |= SDL_FLIP_HORIZONTAL;
	}
	if (item.flip_vertical) {
		flags |= SDL_FLIP_VERTICAL;
	}
	return static_cast<SDL_RendererFlip>(flags);
}

SDL2pp::Optional<SDL2pp::Point> Canvas::pivot_of(const Drawable &item) const
{
	if (!item.pivot.has_value()) {
		return SDL2pp::NullOpt;
	}
	return item.pivot.value();
}

void Canvas::clear(const SDL2pp::Color &color)
{
	renderer.SetDrawColor(color);
	renderer.Clear();
}

void Canvas::fill(const SDL2pp::Rect &rect, const SDL2pp::Color &color)
{
	renderer.SetDrawColor(color);
	renderer.FillRect(rect);
}

void Canvas::present()
{
	renderer.Present();
}

SDL2pp::Point Canvas::screen_size() const
{
	return renderer.GetOutputSize();
}

void Canvas::draw(const Drawable &item)
{
	SDL2pp::Texture &texture = item.sprite.texture.get();
	SDL2pp::Color tint = item.tint.value_or(no_tint);
	texture.SetColorMod(tint.GetRed(), tint.GetGreen(), tint.GetBlue());
	texture.SetAlphaMod(item.alpha.value_or(SDL_ALPHA_OPAQUE));
	renderer.Copy(texture, item.sprite.src, item.dst, item.angle,
		      pivot_of(item), flip_of(item));
}

SDL2pp::Texture Canvas::create_target(int width, int height)
{
	SDL2pp::Texture target(renderer, SDL_PIXELFORMAT_RGBA8888,
			       SDL_TEXTUREACCESS_TARGET, width, height);
	SDL_SetTextureScaleMode(target.Get(), SDL_ScaleModeLinear);
	return target;
}

void Canvas::draw_on(SDL2pp::Texture &target)
{
	renderer.SetTarget(target);
}

void Canvas::draw_on_screen()
{
	renderer.SetTarget();
}

SDL2pp::Texture Canvas::render_text(SDL2pp::Font &font, const std::string &text,
				    const SDL2pp::Color &color)
{
	return SDL2pp::Texture(renderer, font.RenderText_Solid(text, color));
}
