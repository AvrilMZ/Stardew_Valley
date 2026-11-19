#include "click_controller.h"

#include <memory>

#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/msg_tile_action.h"

using Protocol::Client::Message::Opcode;
using Protocol::Client::Message::TileAction;

ClickController::ClickController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	const WorldView &world_view, const Inventory &inventory,
	PlayersState &players)
	: command_queue(command_queue)
	, world_view(world_view)
	, inventory(inventory)
	, players(players)
{
}

void ClickController::use_item(int screen_x, int screen_y)
{
	const InventorySlot &slot = inventory.slot(inventory.get_selected());
	ToolAction action = tool_action_of(slot.item_id);
	if (action != ToolAction::NONE) {
		players.start_local_tool_use(action);
	}
	command_queue.push(std::make_shared<TileAction>(
		Opcode::USE_ITEM, world_view.tile_at(screen_x, screen_y)));
}

void ClickController::interact(int screen_x, int screen_y)
{
	command_queue.push(std::make_shared<TileAction>(
		Opcode::INTERACT, world_view.tile_at(screen_x, screen_y)));
}

bool ClickController::handle_event(const SDL_Event &event)
{
	if (event.type != SDL_MOUSEBUTTONDOWN)
		return false;

	if (event.button.button == SDL_BUTTON_LEFT) {
		use_item(event.button.x, event.button.y);
		return true;
	}
	if (event.button.button == SDL_BUTTON_RIGHT) {
		interact(event.button.x, event.button.y);
		return true;
	}
	return false;
}
