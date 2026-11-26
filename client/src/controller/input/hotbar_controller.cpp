#include "hotbar_controller.h"

#include <algorithm>
#include <cstdint>
#include <memory>

#include "client/src/sound/sound_constants.h"
#include "client/src/sound/sound_manager.h"
#include "common/protocol/client/message/msg_select_slot.h"

using Protocol::Client::Message::SelectSlot;

HotbarController::HotbarController(Queue<std::shared_ptr<ClientMsg> > &commands,
				   const Inventory &inv, SoundManager &sounds)
	: command_queue(commands)
	, inventory(inv)
	, sounds(sounds)
{
}

bool HotbarController::handle_event(const SDL_Event &event)
{
	if (event.type == SDL_KEYDOWN)
		return handle_key(event);
	if (event.type == SDL_MOUSEWHEEL)
		return handle_wheel(event);
	return false;
}

// Keys 1 to 9 select slots 0 to 8.
bool HotbarController::handle_key(const SDL_Event &event)
{
	SDL_Scancode key = event.key.keysym.scancode;
	if (key < SDL_SCANCODE_1 || key > SDL_SCANCODE_9)
		return false;

	if (!event.key.repeat)
		request(static_cast<std::size_t>(key - SDL_SCANCODE_1));
	return true;
}

// Wheel down moves the selection to the left, wheel up to the right.
bool HotbarController::handle_wheel(const SDL_Event &event)
{
	int steps = event.wheel.y;
	if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
		steps = -steps;
	if (steps == 0)
		return false;

	int last = static_cast<int>(inventory.size()) - 1;
	int current = static_cast<int>(inventory.get_selected());
	int next = std::clamp(current + steps, 0, last);
	request(static_cast<std::size_t>(next));
	return true;
}

void HotbarController::request(std::size_t slot)
{
	if (slot >= inventory.size() || slot == inventory.get_selected())
		return;

	command_queue.push(
		std::make_shared<SelectSlot>(static_cast<uint8_t>(slot)));
	sounds.play_next("tool_swap", SoundEvents::TOOL_SWAP);
}
