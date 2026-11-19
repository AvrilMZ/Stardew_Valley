#include "text_label.h"

#include <string>

TextLabel::TextLabel(SDL2pp::Renderer &sdl_renderer, SDL2pp::Font &text_font,
		     const SDL2pp::Color &text_color,
		     std::optional<TextOutline> text_outline)
	: renderer(sdl_renderer)
	, font(text_font)
	, color(text_color)
	, outline(text_outline)
{
}

void TextLabel::set_text(const std::string &new_text)
{
	if (new_text == text)
		return;

	text = new_text;
	if (text.empty()) {
		texture.reset();
		outline_texture.reset();
		return;
	}

	texture.emplace(renderer, font.RenderUTF8_Solid(text, color));
	if (outline.has_value())
		render_outline();
}

void TextLabel::render_outline()
{
	const TextOutline &border = outline.value();
	font.SetOutline(border.px);
	outline_texture.emplace(renderer,
				font.RenderText_Solid(text, border.color));
	font.SetOutline(0);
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

	if (outline_texture.has_value()) {
		int px = outline.value().px;
		SDL2pp::Point border = outline_texture.value().GetSize();
		renderer.Copy(outline_texture.value(), SDL2pp::NullOpt,
			      SDL2pp::Rect(x - px, y - px, border.x, border.y));
	}

	SDL2pp::Point size = texture->GetSize();
	renderer.Copy(*texture, SDL2pp::NullOpt,
		      SDL2pp::Rect(x, y, size.x, size.y));
}
