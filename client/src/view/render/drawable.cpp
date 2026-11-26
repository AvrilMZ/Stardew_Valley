#include "drawable.h"

Drawable::Drawable(const Sprite &sprite, const SDL2pp::Rect &dst, bool flip)
	: sprite(sprite)
	, dst(dst)
	, flip(flip)
{
}

int Drawable::base_y() const
{
	if (sort_y.has_value()) {
		return sort_y.value();
	}
	return dst.y + dst.h;
}

bool Drawable::operator<(const Drawable &other) const
{
	return base_y() < other.base_y();
}
