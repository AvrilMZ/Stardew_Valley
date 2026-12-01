#ifndef __HEALTH_BAR_H__
#define __HEALTH_BAR_H__

#include <SDL2pp/SDL2pp.hh>

// A health bar to draw over the world: the whole bar in world px, and the
// health left, from 0 (empty) to 1 (full).
struct HealthBar {
	SDL2pp::Rect area;
	double fraction;
};

#endif // __HEALTH_BAR_H__
