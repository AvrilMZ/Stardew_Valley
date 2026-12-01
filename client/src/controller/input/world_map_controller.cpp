#include "world_map_controller.h"

#include "common/protocol/client/message/msg_map_toggle.h"

using Protocol::Client::Message::MapToggle;
using Protocol::Client::Message::Opcode;

WorldMapController::WorldMapController(
	Queue<std::shared_ptr<ClientMsg> > &command_queue,
	WorldMapState &world_map)
	: command_queue(command_queue)
	, world_map(world_map)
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
		  { SDL_SCANCODE_M, [this]() { close(); } },
		  { SDL_SCANCODE_ESCAPE, [this]() { close(); } },
	  })
{
}

bool WorldMapController::is_open_key(const SDL_Event &event) const
{
	return event.type == SDL_KEYDOWN && !event.key.repeat &&
	       event.key.keysym.scancode == SDL_SCANCODE_M;
}

void WorldMapController::open()
{
	command_queue.push(std::make_shared<MapToggle>(Opcode::MAP_OPEN));
	world_map.open();
}

void WorldMapController::close()
{
	command_queue.push(std::make_shared<MapToggle>(Opcode::MAP_CLOSE));
	world_map.close();
}

void WorldMapController::handle_key(const SDL_Event &event)
{
	if (event.key.repeat) {
		return;
	}
	auto it = KEY_ACTIONS.find(event.key.keysym.scancode);
	if (it != KEY_ACTIONS.end()) {
		it->second();
	}
}

bool WorldMapController::handle_event(const SDL_Event &event)
{
	if (!world_map.is_open()) {
		return false;
	}
	auto it = EVENT_HANDLERS.find(event.type);
	if (it == EVENT_HANDLERS.end()) {
		return false;
	}
	it->second(event);
	return true;
}

bool WorldMapController::open_on_key(const SDL_Event &event)
{
	if (!is_open_key(event)) {
		return false;
	}
	open();
	return true;
}
