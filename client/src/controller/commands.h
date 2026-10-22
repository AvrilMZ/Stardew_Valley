#ifndef __COMMANDS_H__
#define __COMMANDS_H__

#include "common/direction.h"

// The sender turns them into protocol messages (Move / StopMove).
struct MoveCommand {
	bool moving;
	Direction direction;
};

#endif // __COMMANDS_H__
