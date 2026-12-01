#include "settings_controller.h"

#include <optional>

#include "client/src/view/constants/layout.h"

using Layout::Settings::STEP_PERCENT;

SettingsController::SettingsController(const WorldView &world_view,
				       SettingsState &settings_state,
				       MenuState &menu_state,
				       SoundManager &sounds)
	: world_view(world_view)
	, settings(settings_state)
	, menu(menu_state)
	, sounds(sounds)
	, EVENT_HANDLERS({
		  { SDL_KEYDOWN,
		    [this](const SDL_Event &e) { handle_key(e); } },
		  { SDL_KEYUP, [](const SDL_Event &) {} },
		  { SDL_TEXTINPUT, [](const SDL_Event &) {} },
		  { SDL_MOUSEBUTTONDOWN,
		    [this](const SDL_Event &e) { handle_click(e); } },
		  { SDL_MOUSEBUTTONUP, [](const SDL_Event &) {} },
		  { SDL_MOUSEWHEEL, [](const SDL_Event &) {} },
	  })
	, KEY_ACTIONS({
		  { SDL_SCANCODE_ESCAPE, [this]() { back(); } },
	  })
	, BUTTON_ACTIONS({
		  { SettingsButton::MUSIC_LOWER,
		    [this]() { change_music(-STEP_PERCENT); } },
		  { SettingsButton::MUSIC_RAISE,
		    [this]() { change_music(STEP_PERCENT); } },
		  { SettingsButton::EFFECTS_LOWER,
		    [this]() { change_effects(-STEP_PERCENT); } },
		  { SettingsButton::EFFECTS_RAISE,
		    [this]() { change_effects(STEP_PERCENT); } },
		  { SettingsButton::OK, [this]() { back(); } },
	  })
{
}

void SettingsController::change_music(int delta)
{
	settings.change_music(delta);
	sounds.set_music_volume(settings.music());
}

void SettingsController::change_effects(int delta)
{
	settings.change_effects(delta);
	sounds.set_effects_volume(settings.effects());
}

void SettingsController::back()
{
	settings.close();
	menu.open();
}

void SettingsController::handle_key(const SDL_Event &event)
{
	if (event.key.repeat) {
		return;
	}
	auto it = KEY_ACTIONS.find(event.key.keysym.scancode);
	if (it != KEY_ACTIONS.end()) {
		it->second();
	}
}

void SettingsController::handle_click(const SDL_Event &event)
{
	if (event.button.button != SDL_BUTTON_LEFT) {
		return;
	}
	std::optional<SettingsButton> button =
		world_view.settings_button_at(event.button.x, event.button.y);
	if (button.has_value()) {
		BUTTON_ACTIONS.at(button.value())();
	}
}

bool SettingsController::handle_event(const SDL_Event &event)
{
	if (!settings.is_open()) {
		return false;
	}
	auto it = EVENT_HANDLERS.find(event.type);
	if (it == EVENT_HANDLERS.end()) {
		return false;
	}
	it->second(event);
	return true;
}
