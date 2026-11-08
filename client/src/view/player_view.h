#ifndef __PLAYER_VIEW_H__
#define __PLAYER_VIEW_H__

#include <cstdint>
#include <map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "animation/animation.h"
#include "render/camera.h"
#include "render/render_item.h"
#include "client/src/model/player_manager.h"

class PlayerView {
    private:
	std::map<uint16_t, Animation> walks;

	SDL2pp::Rect sheet_frame(int col, Direction dir) const;
	SDL2pp::Rect world_rect(const Player &player) const;
	int current_column(uint16_t id, const Player &player) const;
	RenderItem make_item(uint16_t id, const Player &player,
			     const SDL2pp::Rect &dst) const;

	PlayerView(const PlayerView &) = delete;
	PlayerView &operator=(const PlayerView &) = delete;

    public:
	PlayerView() = default;

	void update(const PlayerManager &players, uint64_t it);
	void collect(const PlayerManager &players, const Camera &camera,
		     std::vector<RenderItem> &items) const;

	~PlayerView() = default;
};

#endif // __PLAYER_VIEW_H__
