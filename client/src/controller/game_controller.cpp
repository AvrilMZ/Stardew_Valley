#include "game_controller.h"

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
{
}

bool GameController::handle_event(const SDL_Event &event)
{
	if (event.type == SDL_QUIT)
		return false;

	// Between two days: takes every input.
	if (sleep.handle_event(event)) {
		movement.clear();
		return true;
	}

	if (dialog.handle_event(event)) {
		movement.clear();
		return true;
	}
	// Open chest: takes every input.
	if (chest.handle_event(event)) {
		movement.clear();
		return true;
	}
	// Open world map: takes every input.
	if (world_map.handle_event(event)) {
		movement.clear();
		return true;
	}
	// Open settings: takes every input.
	if (settings.handle_event(event)) {
		movement.clear();
		return true;
	}
	// Open menu: takes every input. False ends the game loop.
	if (menu.handle_event(event)) {
		movement.clear();
		return !menu.wants_to_quit();
	}
	if (chat.handle_event(event)) {
		if (chat.is_open())
			movement.clear();
		return true;
	}
	if (community.handle_event(event)) {
		movement.clear();
		return true;
	}
	// Closed map: M opens it, unless the chat took it.
	if (world_map.open_on_key(event)) {
		movement.clear();
		return true;
	}
	// Closed menu: Esc opens it, unless the chat or the panel took it.
	if (menu.open_on_escape(event)) {
		movement.clear();
		return true;
	}
	if (movement.handle_event(event))
		return true;
	if (hotbar.handle_event(event))
		return true;
	if (click.handle_event(event))
		return true;
	return true;
}

bool GameController::process_events()
{
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (!handle_event(event))
			return false;
	}
	return true;
}
