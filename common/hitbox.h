#ifndef __HITBOX_H__
#define __HITBOX_H__

// Part of an entity that collides, relative to its position, in world units.
struct Hitbox {
	int x;
	int y;
	int w;
	int h;
};

#endif // __HITBOX_H__
