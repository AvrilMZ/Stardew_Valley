#ifndef __GAME_CONTROLLER_H__
#define __GAME_CONTROLLER_H__

#include <memory>
#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/controller/chat/chat_controller.h"
#include "client/src/controller/input/chest_controller.h"
#include "client/src/controller/input/hotbar_controller.h"
#include "client/src/controller/input/movement_controller.h"
#include "client/src/controller/input/click_controller.h"
#include "client/src/controller/input/community_controller.h"
#include "client/src/controller/input/dialog_controller.h"
#include "client/src/controller/input/menu_controller.h"
#include "client/src/controller/input/settings_controller.h"
#include "client/src/model/chat_state.h"
#include "client/src/model/chest_state.h"
#include "client/src/model/community_state.h"
#include "client/src/model/dialog_state.h"
#include "client/src/model/inventory.h"
#include "client/src/model/menu_state.h"
#include "client/src/model/players_state.h"
#include "client/src/model/settings_state.h"
#include "client/src/net/client_protocol.h"

// Receives SDL events and hands it to the input controller
class GameController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	// First: while a dialog is shown, it takes every input.
	DialogController dialog;
	// While a chest is open it takes every input; Esc closes the chest
	// instead of opening the menu.
	ChestController chest;
	// While open it takes every input; before the menu, so Esc goes back
	// to it instead of closing it.
	SettingsController settings;
	ChatController chat;
	// After the chat, so C can be typed and the chat used with it open.
	CommunityController community;
	// While open it takes every input; when closed, Esc opens it (after the
	// chat and the community panel, which close with Esc).
	MenuController menu;
	MovementController movement;
	HotbarController hotbar;
	ClickController click;

	// False if the event closes the game.
	bool handle_event(const SDL_Event &event);

	GameController(const GameController &) = delete;
	GameController &operator=(const GameController &) = delete;

    public:
	GameController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
		       const Inventory &inventory, const WorldView &world_view,
		       ChatState &chat_state, PlayersState &players,
		       DialogState &dialogs, CommunityState &community_state,
		       MenuState &menu_state, SettingsState &settings_state,
		       const ChestState &chest_state, SoundManager &sounds);

	// Handles every pending SDL event. False once the player closes the game.
	bool process_events();

	~GameController() = default;
};

#endif // __GAME_CONTROLLER_H__
