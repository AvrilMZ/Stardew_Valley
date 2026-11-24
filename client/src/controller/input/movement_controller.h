#ifndef __MOVEMENT_CONTROLLER_H__
#define __MOVEMENT_CONTROLLER_H__

#include <memory>
#include <vector>

#include <SDL2/SDL.h>

#include "common/direction.h"
#include "common/queue.h"
#include "client/src/net/client_protocol.h"

// Turns the movement keys into Move and StopMove commands and pushes them into the queue.
class MovementController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;

	std::vector<common::Direction> held;
	common::Direction last_pressed = common::Direction::DOWN;

	bool sent_moving = false;
	common::Direction sent_direction = common::Direction::DOWN;

	bool handle_keydown(const SDL_Event &event);
	bool handle_keyup(const SDL_Event &event);
	void push_if_changed();

	MovementController(const MovementController &) = delete;
	MovementController &operator=(const MovementController &) = delete;

    public:
	explicit MovementController(
		Queue<std::shared_ptr<ClientMsg> > &command_queue);

	bool handle_event(const SDL_Event &event);

	void clear();

	~MovementController() = default;
};

#endif // __MOVEMENT_CONTROLLER_H__
