#ifndef __PLAYER_H__
#define __PLAYER_H__

#include <cstdint>

#include "common/direction.h"
#include "client/src/model/actions/tool_action.h"

// Client-side of a player's state received from the server.
// Position is in world units (UNITS_PER_TILE).
class Player {
    private:
	int x;
	int y;
	common::Direction dir;
	bool moving;

	ToolAction action = ToolAction::NONE;
	uint8_t action_seq = 0;
	uint8_t hurt_seq;

    public:
	Player(int start_x, int start_y);

	void update(int new_x, int new_y, common::Direction new_dir,
		    bool walking);
	void start_tool_use(ToolAction new_action);
	void take_hit();

	int get_x() const;
	int get_y() const;
	common::Direction get_direction() const;
	bool is_moving() const;

	ToolAction get_action() const;
	uint8_t get_action_seq() const;
	uint8_t get_hurt_seq() const;
};

#endif // __PLAYER_H__
