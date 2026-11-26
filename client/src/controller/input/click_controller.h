#ifndef __CLICK_CONTROLLER_H_
#define __CLICK_CONTROLLER_H_

#include <memory>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/model/inventory.h"
#include "client/src/model/players_state.h"
#include "client/src/net/client_protocol.h"
#include "client/src/sound/sound_manager.h"
#include "client/src/view/world_view.h"

class ClickController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	const WorldView &world_view;
	const Inventory &inventory;
	PlayersState &players;
	SoundManager &sounds;

	void use_item(int screen_x, int screen_y);
	void interact(int screen_x, int screen_y);

	ClickController(const ClickController &) = delete;
	ClickController &operator=(const ClickController &) = delete;

    public:
	ClickController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
			const WorldView &world_view, const Inventory &inventory,
			PlayersState &players, SoundManager &sounds);

	bool handle_event(const SDL_Event &event);

	~ClickController() = default;
};

#endif // __CLICK_CONTROLLER_H_
