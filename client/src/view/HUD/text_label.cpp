#include "text_label.h"

#include <string>

TextLabel::TextLabel(SDL2pp::Renderer &sdl_renderer, SDL2pp::Font &text_font,
		     const SDL2pp::Color &text_color)
	: renderer(sdl_renderer)
	, font(text_font)
	, color(text_color)
{
}

void TextLabel::set_text(const std::string &new_text)
{
	if (new_text == text)
		return;

	text = new_text;
	if (text.empty()) {
		texture.reset();
		return;
	}

	texture.emplace(renderer, font.RenderText_Solid(text, color));
}

int TextLabel::width() const
{
	return texture ? texture->GetWidth() : 0;
}

int TextLabel::height() const
{
	return texture ? texture->GetHeight() : 0;
}

void TextLabel::draw(int x, int y)
{
	if (!texture)
		return;

	SDL2pp::Point size = texture->GetSize();
	renderer.Copy(*texture, SDL2pp::NullOpt,
		      SDL2pp::Rect(x, y, size.x, size.y));
}
