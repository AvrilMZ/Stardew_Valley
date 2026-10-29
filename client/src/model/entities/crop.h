#ifndef __CROP_H__
#define __CROP_H__

#include <cstdint>

struct Crop {
	int tile_x;
	int tile_y;
	uint8_t type; // que tipo de planta (mas adelante).
	uint8_t stage; // crecimiento de la planta.
};

#endif // __CROP_H__
