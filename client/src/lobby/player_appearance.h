#ifndef __PLAYER_APPEARANCE_H__
#define __PLAYER_APPEARANCE_H__

#include <cstdint>

struct SpriteRect {
	int x;
	int y;
	int width;
	int height;
};

struct Appearance {
	SpriteRect base;
	SpriteRect arms;
	SpriteRect hair;
	SpriteRect shirt;
	SpriteRect pants;
	SpriteRect hats;
	SpriteRect accessories;
	uint8_t hairR;
	uint8_t hairG;
	uint8_t hairB;
};

struct PlayerAppearance {
	Appearance up;
	Appearance down;
	Appearance left;
	Appearance right;
};

#endif // __PLAYER_APPEARANCE_H__
