#include "text_label.h"

#include <string>

TextLabel::TextLabel(Canvas &canvas, SDL2pp::Font &text_font,
		     const SDL2pp::Color &text_color,
		     std::optional<TextOutline> text_outline)
	: canvas(canvas)
	, font(text_font)
	, color(text_color)
	, outline(text_outline)
{
}

void TextLabel::clear_textures()
{
	texture.reset();
	outline_texture.reset();
}

void TextLabel::render_textures()
{
	texture.emplace(canvas.render_text(font, text, color));
	if (outline.has_value()) {
		render_outline();
	}
}

void TextLabel::set_text(const std::string &new_text)
{
	if (new_text == text) {
		return;
	}

	text = new_text;
	if (text.empty()) {
		clear_textures();
	} else {
		render_textures();
	}
}

void TextLabel::render_outline()
{
	const TextOutline &border = outline.value();
	font.SetOutline(border.px);
	outline_texture.emplace(canvas.render_text(font, text, border.color));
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

void TextLabel::draw_texture(SDL2pp::Texture &tex, int x, int y)
{
	SDL2pp::Point size = tex.GetSize();
	Sprite sprite{ tex, SDL2pp::Rect(0, 0, size.x, size.y) };
	canvas.draw(Drawable(sprite, SDL2pp::Rect(x, y, size.x, size.y)));
}

void TextLabel::draw_outline(int x, int y)
{
	if (!outline_texture.has_value()) {
		return;
	}

	int px = outline.value().px;
	draw_texture(outline_texture.value(), x - px, y - px);
}

void TextLabel::draw(int x, int y)
{
	if (!texture) {
		return;
	}

	draw_outline(x, y);
	draw_texture(texture.value(), x, y);
}
