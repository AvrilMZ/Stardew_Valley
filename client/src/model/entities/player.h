#ifndef __PLAYER_H__
#define __PLAYER_H__

#include "common/direction.h"

// Client-side of a player's state received from the server.
// Stores what has to be drawn.
class Player {
    private:
	float x;
	float y;
	Direction dir;
	bool moving;

    public:
	Player(float start_x, float start_y)
		: x(start_x)
		, y(start_y)
		, dir(DOWN)
		, moving(false)
	{
	}

	void update(float new_x, float new_y, Direction new_dir, bool walking)
	{
		x = new_x;
		y = new_y;
		dir = new_dir;
		moving = walking;
	}

	float get_x() const
	{
		return x;
	}

	float get_y() const
	{
		return y;
	}

	Direction get_direction() const
	{
		return dir;
	}

	bool is_moving() const
	{
		return moving;
	}
};

#endif // __PLAYER_H__
