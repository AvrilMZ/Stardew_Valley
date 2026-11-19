#ifndef __GAME_CONTROLLER_H__
#define __GAME_CONTROLLER_H__

#include <memory>
#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/controller/chat/chat_controller.h"
#include "client/src/controller/input/hotbar_controller.h"
#include "client/src/controller/input/movement_controller.h"
#include "client/src/controller/input/click_controller.h"
#include "client/src/model/chat_state.h"
#include "client/src/model/inventory.h"
#include "client/src/model/players_state.h"
#include "client/src/net/client_protocol.h"

// Receives SDL events and hands it to the input controller
class GameController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	ChatController chat;
	MovementController movement;
	HotbarController hotbar;
	ClickController click;

	GameController(const GameController &) = delete;
	GameController &operator=(const GameController &) = delete;

    public:
	GameController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
		       const Inventory &inventory, const WorldView &world_view,
		       ChatState &chat_state, PlayersState &players);

	bool handle_event(const SDL_Event &event);

	~GameController() = default;
};

#endif // __GAME_CONTROLLER_H__
