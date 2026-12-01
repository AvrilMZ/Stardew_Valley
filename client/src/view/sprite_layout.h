#ifndef __SPRITE_LAYOUT_H__
#define __SPRITE_LAYOUT_H__

#include <SDL2pp/SDL2pp.hh>

#include "common/config.h"
#include "client/src/view/SDL/sprite.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/tiles.h"

// Conversions from tiles / world units to screen pixels.
namespace Tiles
{
inline int tile_to_px(int tile)
{
	return tile * PX_PER_TILE;
}

inline int px_to_tile(int px)
{
	return px / PX_PER_TILE;
}

inline SDL2pp::Rect tile_src(int col, int row)
{
	return SDL2pp::Rect(col * TILE_PX, row * TILE_PX, TILE_PX, TILE_PX);
}

// Frame `index` of a horizontal strip whose cells are `cell_w` wide.
// `frame` is the part of each cell that is drawn.
inline SDL2pp::Rect strip_frame(int index, int cell_w,
				const SpriteSizes::SheetRect &frame)
{
	return SDL2pp::Rect(index * cell_w + frame.x, frame.y, frame.w,
			    frame.h);
}

inline int units_to_px(int units)
{
	return units * PX_PER_TILE / UNITS_PER_TILE;
}

inline int feet_x_px(int x_units)
{
	return units_to_px(x_units) + PX_PER_TILE / 2;
}

inline int feet_y_px(int y_units)
{
	return units_to_px(y_units) + PX_PER_TILE;
}

// Point of a sheet, in screen pixels.
inline SDL2pp::Point scaled(const SpriteSizes::SheetPoint &point)
{
	return SDL2pp::Point(point.x * SCALE, point.y * SCALE);
}

inline SDL2pp::Rect place_at(const Sprite &sprite, int x, int y)
{
	return SDL2pp::Rect(x, y, sprite.src.w * SCALE, sprite.src.h * SCALE);
}

inline SDL2pp::Rect place_on_feet(const Sprite &sprite, int feet_x, int feet_y)
{
	int w = sprite.src.w * SCALE;
	int h = sprite.src.h * SCALE;
	return SDL2pp::Rect(feet_x - w / 2, feet_y - h, w, h);
}
} // namespace Tiles

#endif //__SPRITE_LAYOUT_H__
