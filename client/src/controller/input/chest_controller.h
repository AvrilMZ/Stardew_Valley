#ifndef __CHEST_CONTROLLER_H__
#define __CHEST_CONTROLLER_H__

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/model/chest_state.h"
#include "client/src/model/inventory.h"
#include "client/src/net/client_protocol.h"
#include "client/src/view/world_view.h"

// While a chest is open, a click moves an item to the other side: the left
// button the whole slot, the right one a single item. Esc closes it.
class ChestController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using EventHandler = std::function<void(const SDL_Event &)>;
	using KeyAction = std::function<void()>;
	using Side = Protocol::Client::Message::ContainerMoveItem::Side;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	const WorldView &world_view;
	const ChestState &chest;
	const Inventory &inventory;
	// Every input the open chest takes: keys, clicks and the mouse wheel.
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	const std::map<SDL_Scancode, KeyAction> KEY_ACTIONS;
	// How many items each mouse button moves; 0 is the whole slot.
	const std::map<uint8_t, uint8_t> QUANTITY_OF_BUTTON;
	// Where an item clicked on each side goes.
	const std::map<Side, Side> OTHER_SIDE;

	std::size_t size_of(Side side) const;
	const InventorySlot &slot_of(const ChestSlot &slot) const;
	// The first slot of a side with the same item and quality (they
	// stack), or else the first empty one. Empty if the side is full.
	std::optional<std::size_t> target_for(const InventorySlot &item,
					      Side side) const;
	void move_item(const ChestSlot &from, uint8_t quantity);
	// The server answers by closing the chest.
	void request_close();
	void handle_key(const SDL_Event &event);
	void handle_click(const SDL_Event &event);

	ChestController(const ChestController &) = delete;
	ChestController &operator=(const ChestController &) = delete;

    public:
	ChestController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
			const WorldView &world_view, const ChestState &chest,
			const Inventory &inventory);

	// While the chest is open, takes every input. False if it's closed.
	bool handle_event(const SDL_Event &event);

	~ChestController() = default;
};

#endif // __CHEST_CONTROLLER_H__
