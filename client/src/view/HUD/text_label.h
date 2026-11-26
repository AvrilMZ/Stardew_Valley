#ifndef __TEXT_LABEL_H__
#define __TEXT_LABEL_H__

#include <optional>
#include <string>

#include "client/src/view/SDL/canvas.h"
#include <SDL2pp/SDL2pp.hh>

struct TextOutline {
	SDL2pp::Color color;
	int px;
};

// A piece of text drawn on screen.
class TextLabel {
    private:
	Canvas &canvas;
	SDL2pp::Font &font;
	SDL2pp::Color color;
	std::optional<TextOutline> outline;
	std::optional<SDL2pp::Texture> outline_texture;

	std::string text;
	std::optional<SDL2pp::Texture> texture;

	void clear_textures();
	void render_textures();
	void render_outline();
	void draw_texture(SDL2pp::Texture &tex, int x, int y);
	void draw_outline(int x, int y);

	TextLabel(const TextLabel &) = delete;
	TextLabel &operator=(const TextLabel &) = delete;

    public:
	TextLabel(Canvas &canvas, SDL2pp::Font &text_font,
		  const SDL2pp::Color &text_color,
		  std::optional<TextOutline> text_outline = std::nullopt);

	void set_text(const std::string &new_text);
	int width() const;
	int height() const;

	void draw(int x, int y);
};

#endif // __TEXT_LABEL_H__
