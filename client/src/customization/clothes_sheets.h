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
inline constexpr std::array HAIR_PICKS{
	0, 1, 2, 3, 4, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 19, 20, 49, 51, 53
};
inline constexpr std::array SHIRT_PICKS{ 0,  1,	 2,  3,	 4,  5,	 6,  7,
					 8,  9,	 10, 11, 12, 13, 14, 15,
					 16, 17, 18, 19, 20, 21, 22, 23,
					 24, 25, 26, 27, 28, 29, 30, 31 };
inline constexpr std::array PANTS_PICKS{ 5, 6, 7, 14, 15 };
inline constexpr std::array HAT_PICKS{ 0,  1,  2,  4,  5,  15, 16, 17, 18, 19,
				       20, 23, 33, 34, 37, 38, 47, 63, 70 };
inline constexpr std::array ACCESSORY_PICKS{
	0, 4, 8, 10, 11, 12, 13, 15, 16, 17
};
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
