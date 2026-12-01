#include "chest_controller.h"

#include <map>
#include <string>

#include "common/protocol/client/message/msg_container_close.h"
#include "common/protocol/client/message/msg_container_move_item.h"

using Protocol::Client::Message::ContainerClose;
using Protocol::Client::Message::ContainerMoveItem;

ChestController::ChestController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	const WorldView &world_view, const ChestState &chest,
	const Inventory &inventory)
	: command_queue(command_queue)
	, world_view(world_view)
	, chest(chest)
	, inventory(inventory)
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
		  { SDL_SCANCODE_ESCAPE, [this]() { request_close(); } },
	  })
	, QUANTITY_OF_BUTTON({
		  { SDL_BUTTON_LEFT, 0 },
		  { SDL_BUTTON_RIGHT, 1 },
	  })
	, OTHER_SIDE({
		  { Side::CONTAINER, Side::INVENTORY },
		  { Side::INVENTORY, Side::CONTAINER },
	  })
{
}

std::size_t ChestController::size_of(Side side) const
{
	return side == Side::CONTAINER ? chest.size() : inventory.size();
}

const InventorySlot &ChestController::slot_of(const ChestSlot &slot) const
{
	return slot.side == Side::CONTAINER ? chest.slot(slot.index) :
					      inventory.slot(slot.index);
}

std::optional<std::size_t>
ChestController::target_for(const InventorySlot &item, Side side) const
{
	std::optional<std::size_t> empty;
	for (std::size_t i = 0; i < size_of(side); ++i) {
		const InventorySlot &slot = slot_of(ChestSlot{ side, i });
		if (!slot.empty() && slot.item_id == item.item_id &&
		    slot.quality == item.quality) {
			return i;
		}
		if (slot.empty() && !empty.has_value()) {
			empty = i;
		}
	}
	return empty;
}

void ChestController::move_item(const ChestSlot &from, uint8_t quantity)
{
	const InventorySlot &item = slot_of(from);
	if (item.empty()) {
		return;
	}
	Side to = OTHER_SIDE.at(from.side);
	std::optional<std::size_t> target = target_for(item, to);
	if (!target.has_value()) {
		return;
	}
	command_queue.push(std::make_shared<ContainerMoveItem>(
		from.side, static_cast<uint8_t>(from.index), to,
		static_cast<uint8_t>(target.value()), quantity));
}

void ChestController::request_close()
{
	command_queue.push(std::make_shared<ContainerClose>());
}

void ChestController::handle_key(const SDL_Event &event)
{
	if (event.key.repeat) {
		return;
	}
	auto it = KEY_ACTIONS.find(event.key.keysym.scancode);
	if (it != KEY_ACTIONS.end()) {
		it->second();
	}
}

void ChestController::handle_click(const SDL_Event &event)
{
	if (event.button.button == SDL_BUTTON_LEFT &&
	    world_view.chest_ok_at(event.button.x, event.button.y)) {
		request_close();
		return;
	}
	auto quantity = QUANTITY_OF_BUTTON.find(event.button.button);
	if (quantity == QUANTITY_OF_BUTTON.end()) {
		return;
	}
	std::optional<ChestSlot> slot =
		world_view.chest_slot_at(event.button.x, event.button.y);
	if (slot.has_value()) {
		move_item(slot.value(), quantity->second);
	}
}

bool ChestController::handle_event(const SDL_Event &event)
{
	if (!chest.is_open()) {
		return false;
	}
	auto it = EVENT_HANDLERS.find(event.type);
	if (it == EVENT_HANDLERS.end()) {
		return false;
	}
	it->second(event);
	return true;
}
