#ifndef __CLOTHES_SHEETS_H__
#define __CLOTHES_SHEETS_H__

#include <array>

// Where each clothing option is in the character sheets, and
// where it goes on the farmer.
namespace ClothesSheets
{

struct Sheet {
	int columns;
	int step_x;
	int step_y;
	int w;
	int h;
};

inline constexpr Sheet HAIR{ 16, 16, 96, 16, 32 };
inline constexpr Sheet SHIRT{ 16, 8, 32, 8, 8 };
inline constexpr Sheet PANTS{ 10, 192, 688, 16, 32 };
inline constexpr Sheet HAT{ 12, 20, 80, 20, 20 };
inline constexpr Sheet ACCESSORY{ 8, 16, 32, 16, 16 };

// Option k of each enum is the sheet option PICKS[k] (NONE isn't listed).
// Must follow the same order as the options of the lobby
inline constexpr std::array HAIR_PICKS{ 0,  1,	2,  3,	4,  5,	6,  7,
					8,  9,	10, 11, 12, 13, 14, 15,
					17, 19, 20, 22, 23, 24, 25, 26,
					27, 30, 31, 41, 48, 50, 54, 59 };
inline constexpr std::array SHIRT_PICKS{ 0,  1,	 2,  3,	 4,  5,	  6,   7,
					 8,  9,	 10, 11, 12, 13,  14,  15,
					 19, 22, 23, 26, 27, 32,  33,  35,
					 41, 46, 49, 61, 66, 104, 190, 210 };
inline constexpr std::array PANTS_PICKS{ 0, 5, 6, 7, 14, 15 };
inline constexpr std::array HAT_PICKS{ 0,  36, 37, 38, 39, 40, 41, 42, 43,
				       44, 45, 46, 47, 1,  2,  3,  7,  8,
				       9,  10, 25, 48, 61, 63, 67 };
inline constexpr std::array ACCESSORY_PICKS{ 0, 6, 8, 14, 16, 10, 12, 13, 17 };
inline constexpr std::array HAIR_TINTED_ACCESSORIES{ 0, 1, 2, 3, 4, 5 };

// Top-left of each layer, in sheet pixels, from the top-left of the body.
namespace Offset
{
inline constexpr int SHIRT_X = 4;
inline constexpr int SHIRT_Y = 15;
inline constexpr int HAIR_X = 0;
inline constexpr int HAIR_Y = 1;
inline constexpr int ACCESSORY_X = 0;
inline constexpr int ACCESSORY_Y = 2;
inline constexpr int HAT_X = -2;
inline constexpr int HAT_Y = -4;
} // namespace Offset
} // namespace ClothesSheets

#endif // __CLOTHES_SHEETS_H__
