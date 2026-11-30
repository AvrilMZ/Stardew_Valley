#ifndef __SETTINGS_CONTROLLER_H__
#define __SETTINGS_CONTROLLER_H__

#include <functional>
#include <map>

#include <SDL2/SDL.h>

#include "client/src/model/menu_state.h"
#include "client/src/model/settings_state.h"
#include "client/src/sound/sound_manager.h"
#include "client/src/view/world_view.h"

// Changes the volumes with the - and + buttons of the settings panel.
class SettingsController {
    private:
	using EventHandler = std::function<void(const SDL_Event &)>;
	using KeyAction = std::function<void()>;
	using ButtonAction = std::function<void()>;

	const WorldView &world_view;
	SettingsState &settings;
	MenuState &menu;
	SoundManager &sounds;
	// Every input the open panel takes: keys, clicks and the mouse wheel.
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	const std::map<SDL_Scancode, KeyAction> KEY_ACTIONS;
	const std::map<SettingsButton, ButtonAction> BUTTON_ACTIONS;

	// Change the volume in the state and apply it to the sound.
	void change_music(int delta);
	void change_effects(int delta);
	// Closes the panel and opens the menu again.
	void back();
	void handle_key(const SDL_Event &event);
	void handle_click(const SDL_Event &event);

	SettingsController(const SettingsController &) = delete;
	SettingsController &operator=(const SettingsController &) = delete;

    public:
	SettingsController(const WorldView &world_view,
			   SettingsState &settings_state, MenuState &menu_state,
			   SoundManager &sounds);

	bool handle_event(const SDL_Event &event);

	~SettingsController() = default;
};

#endif // __SETTINGS_CONTROLLER_H__
