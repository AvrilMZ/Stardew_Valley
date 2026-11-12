#ifndef __TEXT_LABEL_H__
#define __TEXT_LABEL_H__

#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

// A piece of text drawn on screen.
class TextLabel {
    private:
	SDL2pp::Renderer &renderer;
	SDL2pp::Font &font;
	SDL2pp::Color color;

	std::string text;
	std::optional<SDL2pp::Texture> texture;

	TextLabel(const TextLabel &) = delete;
	TextLabel &operator=(const TextLabel &) = delete;

    public:
	TextLabel(SDL2pp::Renderer &sdl_renderer, SDL2pp::Font &text_font,
		  const SDL2pp::Color &text_color);

	void set_text(const std::string &new_text);
	// Size on screen of the current text (0 if there is no text).
	int width() const;
	int height() const;

	void draw(int x, int y);
};

#endif // __TEXT_LABEL_H__
