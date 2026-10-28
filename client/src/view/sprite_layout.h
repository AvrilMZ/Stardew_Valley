#ifndef __SPRITE_LAYOUT_H__
#define __SPRITE_LAYOUT_H__

#include <array>
#include <vector>
#include <string>

#include "common/config.h"

inline const std::string FARMER_SHEET = "farmer/farmer_base.png";
inline constexpr int TILE_PX = 16;
inline constexpr int SCALE = 3;

inline int tiles_to_px(float tiles)
{
	return tiles * TILE_PX * SCALE;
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
