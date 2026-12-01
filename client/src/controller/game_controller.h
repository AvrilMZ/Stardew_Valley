#ifndef __GAME_CONTROLLER_H__
#define __GAME_CONTROLLER_H__

#include <functional>
#include <memory>
#include <vector>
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
#include "client/src/controller/input/world_map_controller.h"
#include "client/src/controller/input/sleep_controller.h"
#include "client/src/model/chat_state.h"
#include "client/src/model/chest_state.h"
#include "client/src/model/community_state.h"
#include "client/src/model/dialog_state.h"
#include "client/src/model/sleep_state.h"
#include "client/src/model/inventory.h"
#include "client/src/model/menu_state.h"
#include "client/src/model/players_state.h"
#include "client/src/model/settings_state.h"
#include "client/src/model/world_map_state.h"
#include "client/src/net/client_protocol.h"

// Receives SDL events and hands it to the input controller
class GameController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	// True if it took the event.
	using InputHandler = std::function<bool(const SDL_Event &)>;

	SleepController sleep;
	DialogController dialog;
	ChestController chest;
	WorldMapController world_map;
	SettingsController settings;
	ChatController chat;
	CommunityController community;
	MenuController menu;
	MovementController movement;
	HotbarController hotbar;
	ClickController click;

	// Open panels take every input, before the menu and the chat.
	const std::vector<InputHandler> PANELS;
	// Asked after the chat.
	const std::vector<InputHandler> PANELS_AFTER_CHAT;
	// Playing: walking, picking a slot, clicking the world.
	const std::vector<InputHandler> GAMEPLAY;

	// True if one of the handlers took the event.
	bool any_takes(const std::vector<InputHandler> &handlers,
		       const SDL_Event &event) const;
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
		       const ChestState &chest_state,
		       WorldMapState &world_map_state, SleepState &sleep_state,
		       SoundManager &sounds);

	bool process_events();

	~GameController() = default;
};

#endif // __GAME_CONTROLLER_H__
