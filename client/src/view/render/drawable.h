#ifndef __DRAWABLE_H__
#define __DRAWABLE_H__

#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "../SDL/sprite.h"

// A sprite and how to draw it.
struct Drawable {
	Sprite sprite;
	SDL2pp::Rect dst;
	// Caja física de interacción (en píxeles), si el sprite tiene una.
	// Se usa para hit-testing; el dibujo sigue usando `dst`.
	std::optional<SDL2pp::Rect> hitbox;
	bool flip = false;
	std::optional<int> sort_y;

	// Rotation in degrees, around the pivot.
	double angle = 0.0;
	// Point (relative to dst) the sprite rotates around.
	std::optional<SDL2pp::Point> pivot;
	std::optional<SDL2pp::Color> tint;

	Drawable(const Sprite &sprite, const SDL2pp::Rect &dst,
		 bool flip = false);

	// Where the sprite touches the ground. Used for z-ordering.
	int base_y() const;

	bool operator<(const Drawable &other) const;
};

#endif // __DRAWABLE_H__
