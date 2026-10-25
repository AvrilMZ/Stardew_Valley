#include "game_controller.h"

#include <memory>

GameController::GameController(Queue<std::shared_ptr<ClientMsg> > &command_queue)
	: movement(command_queue)
{
}

bool GameController::handle_event(const SDL_Event &event)
{
	if (event.type == SDL_QUIT)
		return false;

	if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
		return false;

	if (movement.handle_event(event))
		return true;
	return true;
}
