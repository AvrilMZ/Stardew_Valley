#ifndef __COMMUNITY_CONTROLLER_H__
#define __COMMUNITY_CONTROLLER_H__

#include <functional>
#include <map>
#include <memory>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/model/community_state.h"
#include "client/src/net/client_protocol.h"
#include "client/src/view/world_view.h"

// Opens and closes the community center panel, and claims the sets whose
// button is clicked. While it is open it takes every key and click, so the
// player doesn't move behind it.
// TEMPORARY: the panel opens with C until the server tells the client to
// open it when the player clicks the community center building.
class CommunityController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using EventHandler = std::function<void(const SDL_Event &)>;
	using KeyAction = std::function<void()>;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	const WorldView &world_view;
	CommunityState &community;
	// Every input the open panel takes: keys, clicks and the mouse wheel.
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	// Keys that do something while the panel is open.
	const std::map<SDL_Scancode, KeyAction> KEY_ACTIONS;

	bool is_open_key(const SDL_Event &event) const;
	void handle_key(const SDL_Event &event);
	void handle_click(const SDL_Event &event);

	CommunityController(const CommunityController &) = delete;
	CommunityController &operator=(const CommunityController &) = delete;

    public:
	CommunityController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
			    const WorldView &world_view,
			    CommunityState &community_state);

	// True if the event was taken by the panel.
	bool handle_event(const SDL_Event &event);

	~CommunityController() = default;
};

#endif // __COMMUNITY_CONTROLLER_H__
