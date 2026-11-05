#ifndef __SPRITE_LAYOUT_H__
#define __SPRITE_LAYOUT_H__

#include <cstdint>
#include <string>
#include <vector>

#include "common/config.h"

inline const std::string FARMER_SHEET = "farmer/farmer_base.png";
inline const std::string TOOLS_SHEET = "tools/tools.png";
inline const std::string WEAPONS_SHEET = "tools/weapons.png";
inline const std::string GROUND_TILESET = "map/ground_01_16x16.png";
inline constexpr int TILE_PX = 16; // size of a tile in the sprite sheets
inline constexpr int SCALE = 3;

// Size on screen of one tile.
inline constexpr int PX_PER_TILE = TILE_PX * SCALE;

inline int tile_to_px(int tile)
{
	return tile * PX_PER_TILE;
}

// Player positions come from the server in world units (UNITS_PER_TILE per
// tile), so a player can be between two tiles.
inline int units_to_px(int units)
{
	return units * PX_PER_TILE / UNITS_PER_TILE;
}

// Feet of a character: horizontal center and bottom edge of the square it
// stands on, given its position in world units.
inline int feet_x_px(int x_units)
{
	return units_to_px(x_units) + PX_PER_TILE / 2;
}

inline int feet_y_px(int y_units)
{
	return units_to_px(y_units) + PX_PER_TILE;
}

struct SpriteLayout {
	int frame_w = 16;
	int frame_h = 32;
	int x_offset = 0;
	int y_offset = 0;
	int arms_offset = 96;
	std::vector<int> walk_sequence = { 0, 1, 0, 2 };
	uint32_t step_ms = 133;
};

#endif //__SPRITE_LAYOUT_H__
