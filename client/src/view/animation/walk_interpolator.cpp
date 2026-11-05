#include "walk_interpolator.h"

#include <algorithm>
#include <cstdlib>
#include <unordered_map>

// PROVISORIO
static constexpr uint64_t DEFAULT_MS_PER_TILE = 250;

// PROVISORIO
static constexpr uint64_t MAX_STEP_MS = 1000;

static const std::unordered_map<Direction, SDL2pp::Point> DIRECTION_TO_STEP = {
	{ UP, SDL2pp::Point(0, -1) },
	{ DOWN, SDL2pp::Point(0, 1) },
	{ LEFT, SDL2pp::Point(-1, 0) },
	{ RIGHT, SDL2pp::Point(1, 0) },
};

static SDL2pp::Point step_offset(Direction dir, int tile_px)
{
	auto step = DIRECTION_TO_STEP.find(dir);
	if (step == DIRECTION_TO_STEP.end())
		return SDL2pp::Point(0, 0);
	return step->second * tile_px;
}

static int distance(const SDL2pp::Point &a, const SDL2pp::Point &b)
{
	return std::abs(b.x - a.x) + std::abs(b.y - a.y);
}

static int move_axis(int &value, int goal, int max_px)
{
	int px = std::min(std::abs(goal - value), max_px);
	value += goal > value ? px : -px;
	return px;
}

WalkInterpolator::WalkInterpolator(const SDL2pp::Point &start, int tile_size_px,
				   uint64_t now_ms)
	: tile_px(tile_size_px)
	, drawn(start)
	, confirmed(start)
	, ms_per_tile(DEFAULT_MS_PER_TILE)
	, last_update_ms(now_ms)
{
}

void WalkInterpolator::update(const SDL2pp::Point &server_tile, bool walking,
			      Direction dir, uint64_t now_ms)
{
	uint64_t elapsed_ms = now_ms - last_update_ms;
	last_update_ms = now_ms;

	if (server_tile != confirmed)
		on_new_tile(server_tile, now_ms);

	SDL2pp::Point goal = confirmed;
	if (walking)
		goal += step_offset(dir, tile_px);

	advance_toward(goal, elapsed_ms);
}

void WalkInterpolator::on_new_tile(const SDL2pp::Point &tile, uint64_t now_ms)
{
	if (distance(confirmed, tile) != tile_px) {
		snap_to(tile);
		return;
	}
	learn_speed(now_ms);
	confirmed = tile;
}

void WalkInterpolator::snap_to(const SDL2pp::Point &tile)
{
	confirmed = tile;
	drawn = tile;
	pending = 0;
	has_last_step = false;
}

// The time between two steps is the walking speed.
void WalkInterpolator::learn_speed(uint64_t now_ms)
{
	uint64_t since_last_step = now_ms - last_step_ms;
	if (has_last_step && since_last_step <= MAX_STEP_MS)
		ms_per_tile = std::max<uint64_t>(
			1, (3 * ms_per_tile + since_last_step) / 4);

	has_last_step = true;
	last_step_ms = now_ms;
}

// Moves the drawn position at walking speed.
void WalkInterpolator::advance_toward(const SDL2pp::Point &goal,
				      uint64_t elapsed_ms)
{
	int px = pixels_to_advance(elapsed_ms);

	int moved_px = move_axis(drawn.x, goal.x, px);
	moved_px += move_axis(drawn.y, goal.y, px - moved_px);
	moved = moved_px > 0;

	if (drawn == goal)
		pending = 0;
}

int WalkInterpolator::pixels_to_advance(uint64_t elapsed_ms)
{
	pending += elapsed_ms * static_cast<uint64_t>(tile_px);
	int px = static_cast<int>(pending / ms_per_tile);
	pending %= ms_per_tile;
	return px;
}

const SDL2pp::Point &WalkInterpolator::position() const
{
	return drawn;
}

bool WalkInterpolator::is_moving() const
{
	return moved;
}
