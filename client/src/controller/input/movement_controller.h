#ifndef __MOVEMENT_CONTROLLER_H__
#define __MOVEMENT_CONTROLLER_H__

#include <vector>

#include <SDL2/SDL.h>

#include "common/direction.h"
#include "common/queue.h"
#include "controller/commands.h"

// Turns the movement keys into MoveCommands and pushes them to the queue.
class MovementController {
    private:
	Queue<MoveCommand> &command_queue;

	std::vector<Direction> held;
	Direction last_pressed = DOWN;

	bool sent_moving = false;
	Direction sent_direction = DOWN;

	bool handle_keydown(const SDL_Event &event);
	bool handle_keyup(const SDL_Event &event);
	void push_if_changed();

	MovementController(const MovementController &) = delete;
	MovementController &operator=(const MovementController &) = delete;

    public:
	explicit MovementController(Queue<MoveCommand> &command_queue);

	bool handle_event(const SDL_Event &event);

	void clear();
};

#endif // __MOVEMENT_CONTROLLER_H__
