#ifndef __PLAYER_BODY_H__
#define __PLAYER_BODY_H__

#include <cstdint>

#include "client/src/view/render/drawable.h"

// The body of a player and its ID.
struct PlayerBody {
	uint16_t id;
	Drawable body;
};

#endif // __PLAYER_BODY_H__
