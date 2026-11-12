#include "click_controller.h"

#include <memory>

#include "common/protocol/client/message/msg_interact.h"
#include "common/protocol/client/message/msg_use_item.h"

using Protocol::Client::Message::Interact;
using Protocol::Client::Message::UseItem;

ClickController::ClickController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	const WorldView &world_view)
	: command_queue(command_queue)
	, world_view(world_view)
{
}

void ClickController::use_item()
{
	command_queue.push(std::make_shared<UseItem>());
}

void ClickController::interact(int screen_x, int screen_y)
{
	command_queue.push(std::make_shared<Interact>(
		world_view.tile_at(screen_x, screen_y)));
}

bool ClickController::handle_event(const SDL_Event &event)
{
	if (event.type != SDL_MOUSEBUTTONDOWN)
		return false;

	if (event.button.button == SDL_BUTTON_LEFT) {
		use_item();
		return true;
	}
	if (event.button.button == SDL_BUTTON_RIGHT) {
		interact(event.button.x, event.button.y);
		return true;
	}
	return false;
}
