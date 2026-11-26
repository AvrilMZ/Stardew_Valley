#ifndef __HOTBAR_CONTROLLER_H__
#define __HOTBAR_CONTROLLER_H__

#include <cstddef>
#include <memory>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/model/inventory.h"
#include "client/src/net/client_protocol.h"
#include "client/src/sound/sound_manager.h"

// Turns the number keys (1-9) and the mouse wheel into SelectSlot commands
// and pushes them into the queue.
class HotbarController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	const Inventory &inventory;
	SoundManager &sounds;

	bool handle_key(const SDL_Event &event);
	bool handle_wheel(const SDL_Event &event);
	void request(std::size_t slot);

	HotbarController(const HotbarController &) = delete;
	HotbarController &operator=(const HotbarController &) = delete;

    public:
	HotbarController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
			 const Inventory &inventory, SoundManager &sounds);

	bool handle_event(const SDL_Event &event);
};

#endif // __HOTBAR_CONTROLLER_H__
