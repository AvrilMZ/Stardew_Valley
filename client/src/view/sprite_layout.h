#ifndef __SPRITE_LAYOUT_H__
#define __SPRITE_LAYOUT_H__

#include <cstdint>
#include <string>
#include <vector>

#include "common/config.h"

inline const std::string FARMER_SHEET = "farmer/farmer_base.png";
inline const std::string TOOLS_SHEET = "tools/tools.png";
inline const std::string GROUND_TILESET = "map/ground_01_16x16.png";
inline constexpr int TILE_PX = 16;
inline constexpr int SCALE = 3;

inline int tiles_to_px(float tiles)
{
	return static_cast<int>(tiles * TILE_PX * SCALE);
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
