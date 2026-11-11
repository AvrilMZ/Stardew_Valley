#ifndef __SPRITE_SIZES_H__
#define __SPRITE_SIZES_H__

#include <cstdint>
#include <vector>

namespace SpriteSizes
{

struct SheetCell {
	int col;
	int row;
};

namespace Farmer
{
inline constexpr int FRAME_W = 16;
inline constexpr int FRAME_H = 32;

inline constexpr int ARMS_OFFSET_PX = 96;

inline const std::vector<int> WALK_COLUMNS = { 0, 1, 0, 2 };
inline constexpr uint32_t STEP_MS = 133;
} // namespace Farmer

namespace ItemIcons
{
inline constexpr SheetCell SHOVEL{ 5, 2 };
inline constexpr SheetCell WATERING_CAN{ 2, 14 };
inline constexpr SheetCell PICKAXE{ 5, 6 };
inline constexpr SheetCell SWORD{ 0, 0 };
} // namespace ItemIcons

namespace Ground
{
inline constexpr SheetCell GRASS{ 2, 2 };
} // namespace Ground

} // namespace SpriteSizes

#endif // __SPRITE_SIZES_H__
