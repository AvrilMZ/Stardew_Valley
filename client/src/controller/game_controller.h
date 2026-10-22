#ifndef __GAME_CONTROLLER_H__
#define __GAME_CONTROLLER_H__

#include <memory>
#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/controller/input/movement_controller.h"
#include "client/src/controller/net/client_protocol.h"

// Receives SDL events and hands it to the input controller
class GameController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	MovementController movement;

	GameController(const GameController &) = delete;
	GameController &operator=(const GameController &) = delete;

    public:
	explicit GameController(
		Queue<std::shared_ptr<ClientMsg> > &command_queue);

	bool handle_event(const SDL_Event &event);
};

#endif // __GAME_CONTROLLER_H__
