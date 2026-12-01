#ifndef __NIGHT_FILTER_H__
#define __NIGHT_FILTER_H__

#include <cstdint>

#include "client/src/model/world_state.h"
#include "client/src/view/SDL/canvas.h"
#include "common/protocol/server/message/dto/game_time_dto.h"

// Darkens the world as the night comes, over the world and under the HUD.
class NightFilter {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;

	Canvas &canvas;
	// 0 by day: nothing is drawn.
	uint8_t alpha;

	uint8_t alpha_at(const GameTime &time) const;

	NightFilter(const NightFilter &) = delete;
	NightFilter &operator=(const NightFilter &) = delete;

    public:
	explicit NightFilter(Canvas &canvas);

	// The caverns have no day and night.
	void update(const WorldState &state);
	void draw();

	~NightFilter() = default;
};

#endif // __NIGHT_FILTER_H__
