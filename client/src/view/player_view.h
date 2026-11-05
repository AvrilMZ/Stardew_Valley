#ifndef __PLAYER_VIEW_H__
#define __PLAYER_VIEW_H__

#include <cstdint>
#include <map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "animation/animation.h"
#include "animation/walk_interpolator.h"
#include "render/camera.h"
#include "render/render_item.h"
#include "client/src/model/player_manager.h"

class PlayerView {
    private:
	std::map<uint16_t, Animation> walks;
	std::map<uint16_t, WalkInterpolator> positions;
	uint64_t frames = 0;

	uint64_t now_ms() const;
	void update_position(uint16_t id, const Player &player);
	bool is_walking(uint16_t id, const Player &player) const;
	int current_column(uint16_t id, const Player &player) const;
	RenderItem make_item(uint16_t id, const Player &player,
			     const SDL2pp::Rect &dst) const;

	PlayerView(const PlayerView &) = delete;
	PlayerView &operator=(const PlayerView &) = delete;

    public:
	PlayerView() = default;

	void update(const PlayerManager &players, uint64_t it);

	SDL2pp::Point drawn_feet(uint16_t id, const Player &player) const;

	void collect(const PlayerManager &players, const Camera &camera,
		     std::vector<RenderItem> &items) const;

	~PlayerView() = default;
};

#endif // __PLAYER_VIEW_H__
