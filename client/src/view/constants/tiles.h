#ifndef __VIEW_CONSTANTS_TILES_H__
#define __VIEW_CONSTANTS_TILES_H__

// Size of a tile and scale of the whole game.

namespace Tiles
{
inline constexpr int TILE_PX = 16;
inline constexpr int SCALE = 3;
// Size on screen of one tile.
inline constexpr int PX_PER_TILE = TILE_PX * SCALE;
} // namespace Tiles

#endif // __VIEW_CONSTANTS_TILES_H__
