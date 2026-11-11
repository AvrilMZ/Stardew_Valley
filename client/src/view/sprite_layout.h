#ifndef __SPRITE_LAYOUT_H__
#define __SPRITE_LAYOUT_H__

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "common/config.h"
#include "client/src/view/SDL/sprite.h"

// Sprite sheets, relative to the assets folder.
namespace Sheets
{
inline const std::string FARMER = "farmer/farmer_base.png";
inline const std::string TOOLS = "tools/tools.png";
inline const std::string WEAPONS = "tools/weapons.png";
inline const std::string GROUND = "map/ground_01_16x16.png";
} // namespace Sheets

// Tile sizes and conversions from tiles / world units to screen pixels.
namespace Tiles
{
inline constexpr int TILE_PX = 16;
inline constexpr int SCALE = 3;

// Size on screen of one tile.
inline constexpr int PX_PER_TILE = TILE_PX * SCALE;

inline int tile_to_px(int tile)
{
	return tile * PX_PER_TILE;
}

// Part of a sheet taken by the TILE_PX x TILE_PX cell at (col, row).
inline SDL2pp::Rect tile_src(int col, int row)
{
	return SDL2pp::Rect(col * TILE_PX, row * TILE_PX, TILE_PX, TILE_PX);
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

inline SDL2pp::Rect place_at(const Sprite &sprite, int x, int y)
{
	return SDL2pp::Rect(x, y, sprite.src.w * SCALE, sprite.src.h * SCALE);
}

// Screen rect of a sprite standing on (feet_x, feet_y): bottom-center anchor.
inline SDL2pp::Rect place_on_feet(const Sprite &sprite, int feet_x, int feet_y)
{
	int w = sprite.src.w * SCALE;
	int h = sprite.src.h * SCALE;
	return SDL2pp::Rect(feet_x - w / 2, feet_y - h, w, h);
}
} // namespace Tiles

#endif //__SPRITE_LAYOUT_H__
