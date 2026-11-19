#ifndef __CROP_H__
#define __CROP_H__

#include <cstdint>

struct Crop {
	int tile_x;
	int tile_y;
	uint8_t type;
	uint8_t stage;
};

#endif // __CROP_H__
