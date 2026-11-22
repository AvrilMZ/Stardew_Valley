#ifndef __DRAWABLE_H__
#define __DRAWABLE_H__

#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "../SDL/sprite.h"

// A sprite and how to draw it.
struct Drawable {
	Sprite sprite;
	SDL2pp::Rect dst;
	bool flip = false;
	std::optional<int> sort_y;

	// Rotation in degrees, around the pivot.
	double angle = 0.0;
	// Point (relative to dst) the sprite rotates around.
	std::optional<SDL2pp::Point> pivot;
	std::optional<SDL2pp::Color> tint;

	Drawable(const Sprite &sprite, const SDL2pp::Rect &dst,
		 bool flip = false)
		: sprite(sprite)
		, dst(dst)
		, flip(flip)
	{
	}

	// Where the sprite touches the ground. Used for z-ordering.
	int base_y() const
	{
		if (sort_y.has_value())
			return sort_y.value();
		return dst.y + dst.h;
	}

	bool operator<(const Drawable &other) const
	{
		return base_y() < other.base_y();
	}
};

#endif // __DRAWABLE_H__
