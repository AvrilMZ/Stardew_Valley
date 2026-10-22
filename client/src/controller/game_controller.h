#ifndef __GAME_CONTROLLER_H__
#define __GAME_CONTROLLER_H__

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "controller/commands.h"
#include "controller/input/movement_controller.h"

// Receives SDL events and hands it to the input controller
class GameController {
    private:
	MovementController movement;

	GameController(const GameController &) = delete;
	GameController &operator=(const GameController &) = delete;

    public:
	explicit GameController(Queue<MoveCommand> &command_queue);

	bool handle_event(const SDL_Event &event);
};

#endif // __GAME_CONTROLLER_H__
