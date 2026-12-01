#ifndef __WORLD_MAP_CONTROLLER_H__
#define __WORLD_MAP_CONTROLLER_H__

#include <functional>
#include <map>
#include <memory>

#include <SDL2/SDL.h>

#include "common/queue.h"
#include "client/src/model/world_map_state.h"
#include "client/src/net/client_protocol.h"

// M opens the world map; M or Esc close it. The server sends the maps when
// it opens, and where the players are while it stays open.
class WorldMapController {
    private:
	using ClientMsg = ClientProtocol::ClientMsg;
	using EventHandler = std::function<void(const SDL_Event &)>;
	using KeyAction = std::function<void()>;

	Queue<std::shared_ptr<ClientMsg> > &command_queue;
	WorldMapState &world_map;
	// Every input the open map takes: keys, clicks and the mouse wheel.
	const std::map<Uint32, EventHandler> EVENT_HANDLERS;
	// Keys that close the open map.
	const std::map<SDL_Scancode, KeyAction> KEY_ACTIONS;

	bool is_open_key(const SDL_Event &event) const;
	void open();
	void close();
	void handle_key(const SDL_Event &event);

	WorldMapController(const WorldMapController &) = delete;
	WorldMapController &operator=(const WorldMapController &) = delete;

    public:
	WorldMapController(Queue<std::shared_ptr<ClientMsg> > &command_queue,
			   WorldMapState &world_map);

	// While the map is open, takes every input. False if it's closed.
	bool handle_event(const SDL_Event &event);
	// While it's closed, M opens it.
	bool open_on_key(const SDL_Event &event);

	~WorldMapController() = default;
};

#endif // __WORLD_MAP_CONTROLLER_H__
