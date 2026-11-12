#ifndef __NINE_SLICE_H__
#define __NINE_SLICE_H__

#include <array>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/SDL/sprite.h"

// Frame that can be drawn at any size without stretching its corners: the
// sprite is cut in 9 parts, the corners are copied as they are, the edges are
// stretched in one direction and the center in both.
class NineSlice {
    private:
	Sprite frame;
	int corner_px;
	int scale; // how many screen pixels each pixel of the sprite takes

	std::array<int, 4> cuts(int start, int size, int corner) const;
	int screen_corner(int dst_size) const;

    public:
	// Sprite drawn at the scale of the world.
	NineSlice(const Sprite &frame, int corner_px);
	// Sprite drawn at another scale (1 for sheets already at screen size).
	NineSlice(const Sprite &frame, int corner_px, int scale);

	void draw(SDL2pp::Renderer &renderer, const SDL2pp::Rect &dst) const;
};

#endif // __NINE_SLICE_H__
