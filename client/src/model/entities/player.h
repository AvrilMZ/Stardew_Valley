#ifndef __PLAYER_H__
#define __PLAYER_H__

#include "common/direction.h"

// Client-side of a player's state received from the server.
// Position is in world units (UNITS_PER_TILE per tile), as the server sends.
class Player {
    private:
	int x;
	int y;
	Direction dir;
	bool moving;

    public:
	Player(int start_x, int start_y);

	void update(int new_x, int new_y, Direction new_dir, bool walking);

	int get_x() const;
	int get_y() const;
	Direction get_direction() const;

	bool is_moving() const;
};

#endif // __PLAYER_H__
