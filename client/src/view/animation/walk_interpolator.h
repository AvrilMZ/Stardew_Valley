#ifndef __WALK_INTERPOLATOR_H__
#define __WALK_INTERPOLATOR_H__

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "common/direction.h"

// Where a player is drawn (world pixels) while walking.
// It is only visual: the real position is always the server's.
class WalkInterpolator {
    private:
	int tile_px;
	SDL2pp::Point drawn;
	SDL2pp::Point confirmed;
	uint64_t ms_per_tile;
	uint64_t last_update_ms;
	uint64_t pending = 0;
	bool moved = false;

	bool has_last_step = false;
	uint64_t last_step_ms = 0;

	void on_new_tile(const SDL2pp::Point &tile, uint64_t now_ms);
	void snap_to(const SDL2pp::Point &tile);
	void learn_speed(uint64_t now_ms);

	void advance_toward(const SDL2pp::Point &goal, uint64_t elapsed_ms);
	int pixels_to_advance(uint64_t elapsed_ms);

    public:
	WalkInterpolator(const SDL2pp::Point &start, int tile_size_px,
			 uint64_t now_ms);

	void update(const SDL2pp::Point &server_tile, bool walking,
		    Direction dir, uint64_t now_ms);

	const SDL2pp::Point &position() const;

	bool is_moving() const;
};

#endif // __WALK_INTERPOLATOR_H__
