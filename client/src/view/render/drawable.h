#ifndef __DRAWABLE_H__
#define __DRAWABLE_H__

#include <cstdint>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "../SDL/sprite.h"

// A sprite and how to draw it.
struct Drawable {
	Sprite sprite;
	SDL2pp::Rect dst;
	// Area that takes clicks, if it differs from dst. Not used for drawing.
	std::optional<SDL2pp::Rect> hitbox;
	// Mirrored left to right.
	bool flip = false;
	// Mirrored upside down.
	bool flip_vertical = false;
	std::optional<int> sort_y;

	// Rotation in degrees, around the pivot.
	double angle = 0.0;
	// Point (relative to dst) the sprite rotates around.
	std::optional<SDL2pp::Point> pivot;
	std::optional<SDL2pp::Color> tint;
	// From 0 (invisible) to 255 (opaque). Empty: opaque.
	std::optional<uint8_t> alpha;

	Drawable(const Sprite &sprite, const SDL2pp::Rect &dst,
		 bool flip = false);

	// Where the sprite touches the ground. Used for z-ordering.
	int base_y() const;

	bool operator<(const Drawable &other) const;
};

#endif // __DRAWABLE_H__
