#ifndef __FARMER_POSE_H__
#define __FARMER_POSE_H__

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/constants/sprite_sizes.h"
#include "common/direction.h"

// How the body of a farmer is drawn this frame.
struct FarmerPose {
	// Cell of the farmer sheet.
	SpriteSizes::SheetCell cell;
	// Where the player looks; picks the clothes' frames.
	common::Direction dir;
	// Where the body goes on screen.
	SDL2pp::Rect dst;
	// Mirrored, when looking left.
	bool flip;
};

#endif // __FARMER_POSE_H__
