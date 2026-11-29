#include "menu_controller.h"

#include <optional>

MenuController::MenuController(const WorldView &world_view,
			       MenuState &menu_state)
	: world_view(world_view)
	, menu(menu_state)
	, quit_requested(false)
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
		  { SDL_SCANCODE_ESCAPE, [this]() { menu.close(); } },
	  })
	, OPTION_ACTIONS({
		  { MenuOption::SETTINGS, []() {} },
		  { MenuOption::MULTIPLAYER_CODE, []() {} },
		  { MenuOption::EXIT, [this]() { quit_requested = true; } },
	  })
{
}

bool MenuController::is_escape(const SDL_Event &event) const
{
	return event.type == SDL_KEYDOWN && !event.key.repeat &&
	       event.key.keysym.scancode == SDL_SCANCODE_ESCAPE;
}

void MenuController::handle_key(const SDL_Event &event)
{
	if (event.key.repeat) {
		return;
	}
	auto it = KEY_ACTIONS.find(event.key.keysym.scancode);
	if (it != KEY_ACTIONS.end()) {
		it->second();
	}
}

void MenuController::handle_click(const SDL_Event &event)
{
	if (event.button.button != SDL_BUTTON_LEFT) {
		return;
	}
	std::optional<MenuOption> option =
		world_view.option_at(event.button.x, event.button.y);
	if (option.has_value()) {
		OPTION_ACTIONS.at(option.value())();
	}
}

bool MenuController::handle_event(const SDL_Event &event)
{
	if (!menu.is_open()) {
		return false;
	}
	auto it = EVENT_HANDLERS.find(event.type);
	if (it == EVENT_HANDLERS.end()) {
		return false;
	}
	it->second(event);
	return true;
}

bool MenuController::open_on_escape(const SDL_Event &event)
{
	if (!is_escape(event)) {
		return false;
	}
	menu.open();
	return true;
}

bool MenuController::wants_to_quit() const
{
	return quit_requested;
}
