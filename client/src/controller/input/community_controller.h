#ifndef __COMMUNITY_CONTROLLER_H__
#define __COMMUNITY_CONTROLLER_H__

#include <functional>
#include <map>

#include <SDL2/SDL.h>

#include "client/src/model/community_state.h"

// Opens and closes the community center panel. While it is open it takes
// every key and click, so the player doesn't move behind it.
// TEMPORARY: the panel opens with C until the server tells the client to
// open it when the player clicks the community center building.
class CommunityController {
    private:
	using EventHandler = std::function<void(const SDL_Event &)>;
	using KeyAction = std::function<void()>;

	CommunityState &community;
	// Every input the open panel takes: keys, clicks and the mouse wheel.
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	// Keys that do something while the panel is open.
	const std::map<SDL_Scancode, KeyAction> KEY_ACTIONS;

	bool is_open_key(const SDL_Event &event) const;
	void handle_key(const SDL_Event &event);

	CommunityController(const CommunityController &) = delete;
	CommunityController &operator=(const CommunityController &) = delete;

    public:
	explicit CommunityController(CommunityState &community_state);

	// True if the event was taken by the panel.
	bool handle_event(const SDL_Event &event);

	~CommunityController() = default;
};

#endif // __COMMUNITY_CONTROLLER_H__
