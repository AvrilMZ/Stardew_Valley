#ifndef __TEXT_LABEL_H__
#define __TEXT_LABEL_H__

#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

struct TextOutline {
	SDL2pp::Color color;
	int px;
};

// A piece of text drawn on screen.
class TextLabel {
    private:
	SDL2pp::Renderer &renderer;
	SDL2pp::Font &font;
	SDL2pp::Color color;
	std::optional<TextOutline> outline;
	std::optional<SDL2pp::Texture> outline_texture;

	std::string text;
	std::optional<SDL2pp::Texture> texture;

	void render_outline();

	TextLabel(const TextLabel &) = delete;
	TextLabel &operator=(const TextLabel &) = delete;

    public:
	TextLabel(SDL2pp::Renderer &sdl_renderer, SDL2pp::Font &text_font,
		  const SDL2pp::Color &text_color,
		  std::optional<TextOutline> text_outline = std::nullopt);

	void set_text(const std::string &new_text);
	// Size on screen of the current text (0 if there is no text).
	int width() const;
	int height() const;

	void draw(int x, int y);
};

#endif // __TEXT_LABEL_H__
