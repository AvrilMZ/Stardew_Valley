#include "community_controller.h"

CommunityController::CommunityController(CommunityState &community_state)
	: community(community_state)
	, EVENT_HANDLERS({
		  { SDL_KEYDOWN,
		    [this](const SDL_Event &e) { handle_key(e); } },
		  { SDL_KEYUP, [](const SDL_Event &) {} },
		  { SDL_TEXTINPUT, [](const SDL_Event &) {} },
		  { SDL_MOUSEBUTTONDOWN, [](const SDL_Event &) {} },
		  { SDL_MOUSEBUTTONUP, [](const SDL_Event &) {} },
		  { SDL_MOUSEWHEEL, [](const SDL_Event &) {} },
	  })
	, KEY_ACTIONS({
		  { SDL_SCANCODE_C, [this]() { community.close(); } },
		  { SDL_SCANCODE_ESCAPE, [this]() { community.close(); } },
	  })
{
}

bool CommunityController::is_open_key(const SDL_Event &event) const
{
	return event.type == SDL_KEYDOWN && !event.key.repeat &&
	       event.key.keysym.scancode == SDL_SCANCODE_C;
}

void CommunityController::handle_key(const SDL_Event &event)
{
	if (event.key.repeat) {
		return;
	}
	auto it = KEY_ACTIONS.find(event.key.keysym.scancode);
	if (it != KEY_ACTIONS.end()) {
		it->second();
	}
}

bool CommunityController::handle_event(const SDL_Event &event)
{
	if (!community.is_open()) {
		if (is_open_key(event)) {
			community.open();
			return true;
		}
		return false;
	}
	auto it = EVENT_HANDLERS.find(event.type);
	if (it == EVENT_HANDLERS.end()) {
		return false;
	}
	it->second(event);
	return true;
}
