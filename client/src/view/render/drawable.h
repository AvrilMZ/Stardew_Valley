#ifndef __DRAWABLE_H__
#define __DRAWABLE_H__

#include <SDL2pp/SDL2pp.hh>

#include "../SDL/sprite.h"

// Something to draw in the world.
struct Drawable {
	Sprite sprite;
	SDL2pp::Rect dst;
	bool flip = false;

	// Where the sprite touches the ground. Used for z-ordering.
	int base_y() const
	{
		return dst.y + dst.h;
	}

	bool operator<(const Drawable &other) const
	{
		return base_y() < other.base_y();
	}
};

#endif // __DRAWABLE_H__
