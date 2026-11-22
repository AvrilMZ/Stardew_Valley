#include "movement_controller.h"

#include <memory>
#include <algorithm>
#include <unordered_map>

#include "common/protocol/client/message/msg_move.h"
#include "common/protocol/client/message/msg_move_stop.h"

using Protocol::Client::Message::Move;
using Protocol::Client::Message::StopMove;

const std::unordered_map<SDL_Scancode, common::Direction> KEY_TO_DIRECTION = {
	{ SDL_SCANCODE_W, common::Direction::UP },
	{ SDL_SCANCODE_S, common::Direction::DOWN },
	{ SDL_SCANCODE_A, common::Direction::LEFT },
	{ SDL_SCANCODE_D, common::Direction::RIGHT },
};

MovementController::MovementController(
	Queue<std::shared_ptr<ClientMsg> > &commands)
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

	common::Direction dir = it->second;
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
	if (moving) {
		command_queue.push(std::make_unique<Move>(last_pressed));
	} else {
		command_queue.push(std::make_unique<StopMove>());
	}
}
