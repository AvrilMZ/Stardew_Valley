#include "game_controller.h"

#include <memory>

GameController::GameController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
			       const Inventory &inventory,
			       const WorldView &world_view)
	: movement(command_queue)
	, hotbar(command_queue, inventory)
	, click(command_queue, world_view)
{
}

bool GameController::handle_event(const SDL_Event &event)
{
	if (event.type == SDL_QUIT)
		return false;

	if (movement.handle_event(event))
		return true;
	if (hotbar.handle_event(event))
		return true;
	if (click.handle_event(event))
		return true;
	return true;
}
