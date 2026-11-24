#ifndef __NINE_SLICE_H__
#define __NINE_SLICE_H__

#include <array>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/SDL/canvas.h"
#include "client/src/view/SDL/sprite.h"

// Sprite that can be stretched to any size without distorting its corners
// (rounded borders, frames, panels). Used by the UI to resize containers.
class NineSlice {
    private:
	struct Grid {
		std::array<int, 4> x;
		std::array<int, 4> y;
	};

	Sprite frame;
	int corner_px;
	int scale;
	const int parts = 3;

	// Returns the 4 cut points
	std::array<int, 4> cuts(int start, int size, int corner) const;
	int screen_corner(int dst_size) const;

	Grid sheet_grid() const;
	Grid screen_grid(const SDL2pp::Rect &dst) const;
	SDL2pp::Rect part(const Grid &grid, int col, int row) const;

    public:
	// Sprite drawn at the scale of the world.
	NineSlice(const Sprite &frame, int corner_px);
	// Sprite drawn at another scale (1 for sheets already at screen size).
	NineSlice(const Sprite &frame, int corner_px, int scale);

	void draw(Canvas &canvas, const SDL2pp::Rect &dst) const;
};

#endif // __NINE_SLICE_H__
