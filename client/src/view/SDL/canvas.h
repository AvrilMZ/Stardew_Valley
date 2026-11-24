#ifndef __CANVAS_H__
#define __CANVAS_H__

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "sprite.h"
#include "client/src/view/render/drawable.h"

// Used for drawing on screen. Works in screen coordinates.
class Canvas {
    private:
	SDL2pp::Renderer &renderer;
	const SDL2pp::Color no_tint{ 255, 255, 255 };

	SDL_RendererFlip flip_of(const Drawable &item) const;
	SDL2pp::Optional<SDL2pp::Point> pivot_of(const Drawable &item) const;

	Canvas(const Canvas &) = delete;
	Canvas &operator=(const Canvas &) = delete;

    public:
	explicit Canvas(SDL2pp::Renderer &renderer);

	void clear(const SDL2pp::Color &color);
	void fill(const SDL2pp::Rect &rect, const SDL2pp::Color &color);
	void present();

	SDL2pp::Point screen_size() const;

	void draw(const Drawable &item);
	SDL2pp::Texture render_text(SDL2pp::Font &font, const std::string &text,
				    const SDL2pp::Color &color);

	~Canvas() = default;
};

#endif // __CANVAS_H__
