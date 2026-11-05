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

// Size on screen of one tile (one world unit).
inline constexpr int PX_PER_TILE = TILE_PX * SCALE;

inline int tile_to_px(int tile)
{
	return tile * PX_PER_TILE;
}

// Feet of a character standing on a tile-
inline int feet_x_px(int tile_x)
{
	return tile_to_px(tile_x) + PX_PER_TILE / 2;
}

inline int feet_y_px(int tile_y)
{
	return tile_to_px(tile_y + 1);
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
