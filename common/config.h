#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <cstdint>

inline constexpr uint64_t FPS = 60;
inline constexpr uint64_t MS_PER_SECOND = 1000;

// Players move in world units, not in whole tiles, so walking is continuous.
// A tile is UNITS_PER_TILE units wide (the size of a tile in the sprites).
inline constexpr int UNITS_PER_TILE = 16;

#endif //__CONFIG_H__
