#include "click_controller.h"

#include <memory>

#include "client/src/sound/sound_constants.h"
#include "client/src/sound/sound_manager.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/msg_tile_action.h"

using Protocol::Client::Message::Opcode;
using Protocol::Client::Message::TileAction;

ClickController::ClickController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	const WorldView &world_view, const Inventory &inventory,
	PlayersState &players, SoundManager &sounds)
	: command_queue(command_queue)
	, world_view(world_view)
	, inventory(inventory)
	, players(players)
	, sounds(sounds)
{
}

void ClickController::use_item(int screen_x, int screen_y)
{
	const InventorySlot &slot = inventory.slot(inventory.get_selected());
	if (slot.item_id == "shovel") {
		sounds.play_next("hoe_hit", SoundEvents::HOE_HIT);
	} else if (slot.item_id == "watering_can") {
		sounds.play_next("glug", SoundEvents::GLUG);
	} else if (slot.item_id == "pickaxe") {
		sounds.play_next("hammer", SoundEvents::HAMMER);
	} else if (slot.item_id == "sword") {
		sounds.play_next("hit_enemy", SoundEvents::HIT_ENEMY);
	}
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
