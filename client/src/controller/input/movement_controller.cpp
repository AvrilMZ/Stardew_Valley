#include "movement_controller.h"

#include <algorithm>
#include <unordered_map>

static const std::unordered_map<SDL_Scancode, Direction> KEY_TO_DIRECTION = {
	{ SDL_SCANCODE_W, UP },
	{ SDL_SCANCODE_S, DOWN },
	{ SDL_SCANCODE_A, LEFT },
	{ SDL_SCANCODE_D, RIGHT },
};

MovementController::MovementController(Queue<MoveCommand> &commands)
	: command_queue(commands)
{
}

bool MovementController::handle_event(const SDL_Event &event)
{
	if (event.type == SDL_KEYDOWN)
		return handle_keydown(event);
	if (event.type == SDL_KEYUP)
		return handle_keyup(event);
	return false;
}

bool MovementController::handle_keydown(const SDL_Event &event)
{
	auto it = KEY_TO_DIRECTION.find(event.key.keysym.scancode);
	if (it == KEY_TO_DIRECTION.end())
		return false;

	if (event.key.repeat)
		return true;

	Direction dir = it->second;
	if (std::find(held.begin(), held.end(), dir) == held.end()) {
		held.push_back(dir);
		last_pressed = dir;
	}
	push_if_changed();
	return true;
}

bool MovementController::handle_keyup(const SDL_Event &event)
{
	auto it = KEY_TO_DIRECTION.find(event.key.keysym.scancode);
	if (it == KEY_TO_DIRECTION.end())
		return false;

	held.erase(std::remove(held.begin(), held.end(), it->second),
		   held.end());
	if (!held.empty()) {
		last_pressed = held.back();
	}
	push_if_changed();
	return true;
}

void MovementController::clear()
{
	held.clear();
	push_if_changed();
}

void MovementController::push_if_changed()
{
	bool moving = !held.empty();
	if (moving == sent_moving && last_pressed == sent_direction)
		return;

	sent_moving = moving;
	sent_direction = last_pressed;
	command_queue.push(MoveCommand{ moving, last_pressed });
}
