#include "community_controller.h"

#include <optional>
#include <string>

#include "common/protocol/client/message/community/msg_claim_set.h"

using Protocol::Client::Message::ClaimSet;

CommunityController::CommunityController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	const WorldView &world_view, CommunityState &community_state)
	: command_queue(command_queue)
	, world_view(world_view)
	, community(community_state)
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

// The server answers with the new state, so the panel shows it claimed.
void CommunityController::handle_click(const SDL_Event &event)
{
	if (event.button.button != SDL_BUTTON_LEFT) {
		return;
	}
	std::optional<std::string> set_id =
		world_view.claim_at(event.button.x, event.button.y);
	if (set_id.has_value()) {
		command_queue.push(std::make_shared<ClaimSet>(set_id.value()));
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
