#ifndef __WORLD_VIEW_H__
#define __WORLD_VIEW_H__

#include <cstdlib>
#include <SDL2pp/SDL2pp.hh>
#include <SDL2/SDL.h>
#include <vector>

#include "animation/animation.h"
#include "SDL/texture_manager.h"
#include "SDL/window_config.h"
#include "common/protocol/server/message/snapshot_dtos/player_state_dto.h"

class WorldView {
    private:
	WorldView(const WorldView &) = delete;
	WorldView &operator=(const WorldView &) = delete;

	using PlayerState = Protocol::Server::Message::SnapDTO::PlayerState;

	SDL2pp::SDL sdl;
	SDL2pp::SDLImage image;
	SDL2pp::Window window;
	SDL2pp::Renderer renderer;

	TextureManager texture_manager;
	Animation farmer_walk;

	int get_row_from_direction(Direction direction) const;

    public:
	explicit WorldView(const WindowConfig &config);

	void set_fullscreen(bool on);

	void draw_farmer(int x, int y, int col, int row);
	void render(uint64_t it, const std::vector<PlayerState> &players);

	~WorldView() = default;
};

#endif //__WORLD_VIEW_H__
