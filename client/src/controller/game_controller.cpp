#include "game_controller.h"

#include <algorithm>
#include <memory>

GameController::GameController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	const Inventory &inventory, const WorldView &world_view,
	ChatState &chat_state, PlayersState &players, DialogState &dialogs,
	CommunityState &community_state, MenuState &menu_state,
	SettingsState &settings_state, const ChestState &chest_state,
	WorldMapState &world_map_state, SleepState &sleep_state,
	SoundManager &sounds)
	: sleep(sleep_state)
	, dialog(command_queue, world_view, dialogs, sleep_state, sounds)
	, chest(command_queue, world_view, chest_state, inventory)
	, world_map(command_queue, world_map_state)
	, settings(world_view, settings_state, menu_state, sounds)
	, chat(command_queue, chat_state)
	, community(command_queue, world_view, community_state)
	, menu(command_queue, world_view, menu_state, settings_state)
	, movement(command_queue)
	, hotbar(command_queue, inventory, sounds)
	, click(command_queue, world_view, inventory, players, sounds)
	, PANELS{
		[this](const SDL_Event &e) { return sleep.handle_event(e); },
		[this](const SDL_Event &e) { return dialog.handle_event(e); },
		[this](const SDL_Event &e) { return chest.handle_event(e); },
		[this](const SDL_Event &e) {
			return world_map.handle_event(e);
		},
		[this](const SDL_Event &e) { return settings.handle_event(e); },
	}
	, PANELS_AFTER_CHAT{
		[this](const SDL_Event &e) {
			return community.handle_event(e);
		},
		// Closed map: M opens it.
		[this](const SDL_Event &e) { return world_map.open_on_key(e); },
		// Closed menu: Esc opens it.
		[this](const SDL_Event &e) { return menu.open_on_escape(e); },
	}
	, GAMEPLAY{
		[this](const SDL_Event &e) { return movement.handle_event(e); },
		[this](const SDL_Event &e) { return hotbar.handle_event(e); },
		[this](const SDL_Event &e) { return click.handle_event(e); },
	}
{
}

bool GameController::any_takes(const std::vector<InputHandler> &handlers,
			       const SDL_Event &event) const
{
	return std::any_of(handlers.begin(), handlers.end(),
			   [&event](const InputHandler &handler) {
				   return handler(event);
			   });
}

bool GameController::handle_event(const SDL_Event &event)
{
	if (event.type == SDL_QUIT) {
		return false;
	}

	if (any_takes(PANELS, event)) {
		movement.clear();
		return true;
	}

	if (menu.handle_event(event)) {
		movement.clear();
		return !menu.wants_to_quit();
	}

	if (chat.handle_event(event)) {
		if (chat.is_open()) {
			movement.clear();
		}
		return true;
	}

	if (any_takes(PANELS_AFTER_CHAT, event)) {
		movement.clear();
		return true;
	}
	any_takes(GAMEPLAY, event);
	return true;
}

bool GameController::process_events()
{
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (!handle_event(event)) {
			return false;
		}
	}
	return true;
}
