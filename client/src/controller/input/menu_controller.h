#ifndef __MENU_CONTROLLER_H__
#define __MENU_CONTROLLER_H__

#include <functional>
#include <map>
#include <memory>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/model/menu_state.h"
#include "client/src/model/settings_state.h"
#include "client/src/net/client_protocol.h"
#include "client/src/view/world_view.h"

// Opens the pause menu with Esc and runs the option whose button is clicked.
class MenuController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using EventHandler = std::function<void(const SDL_Event &)>;
	using KeyAction = std::function<void()>;
	using OptionAction = std::function<void()>;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	const WorldView &world_view;
	MenuState &menu;
	SettingsState &settings;
	// when the player picks exit: the game loop ends.
	bool quit_requested;
	// Every input the open menu takes: keys, clicks and the mouse wheel.
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	// Keys that do something while the menu is open.
	const std::map<SDL_Scancode, KeyAction> KEY_ACTIONS;
	const std::map<MenuOption, OptionAction> OPTION_ACTIONS;

	// Closes the menu and opens the settings in its place.
	void open_settings();
	// Asks the server for the code; it comes back as a message.
	void request_multiplayer_code();
	void request_quit();
	bool is_escape(const SDL_Event &event) const;
	void handle_key(const SDL_Event &event);
	void handle_click(const SDL_Event &event);

	MenuController(const MenuController &) = delete;
	MenuController &operator=(const MenuController &) = delete;

    public:
	MenuController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
		       const WorldView &world_view, MenuState &menu_state,
		       SettingsState &settings_state);

	bool handle_event(const SDL_Event &event);
	bool open_on_escape(const SDL_Event &event);
	bool wants_to_quit() const;

	~MenuController() = default;
};

#endif // __MENU_CONTROLLER_H__
