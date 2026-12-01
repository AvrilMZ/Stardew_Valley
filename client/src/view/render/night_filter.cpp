#include "night_filter.h"

#include <algorithm>

#include "client/src/view/constants/style.h"

using WorldStyle::DAY_START_HOUR;
using WorldStyle::DUSK_START_HOUR;
using WorldStyle::NIGHT_COLOR;
using WorldStyle::NIGHT_FULL_HOUR;
using WorldStyle::NIGHT_MAX_ALPHA;

namespace
{
constexpr int MINUTES_PER_HOUR = 60;
constexpr int HOURS_PER_DAY = 24;
} // namespace

NightFilter::NightFilter(Canvas &canvas)
	: canvas(canvas)
	, alpha(0)
{
}

// Linear from dusk to full night
uint8_t NightFilter::alpha_at(const GameTime &time) const
{
	int hour = time.hour < DAY_START_HOUR ? time.hour + HOURS_PER_DAY :
						time.hour;
	int minutes = hour * MINUTES_PER_HOUR + time.minute;
	double progress =
		static_cast<double>(minutes -
				    DUSK_START_HOUR * MINUTES_PER_HOUR) /
		((NIGHT_FULL_HOUR - DUSK_START_HOUR) * MINUTES_PER_HOUR);
	return static_cast<uint8_t>(NIGHT_MAX_ALPHA *
				    std::clamp(progress, 0.0, 1.0));
}

void NightFilter::update(const WorldState &state)
{
	alpha = state.map().is_dungeon() ? 0 : alpha_at(state.get_game_time());
}

void NightFilter::draw()
{
	if (alpha == 0) {
		return;
	}
	SDL2pp::Point screen = canvas.screen_size();
	SDL2pp::Color color(NIGHT_COLOR.GetRed(), NIGHT_COLOR.GetGreen(),
			    NIGHT_COLOR.GetBlue(), alpha);
	canvas.fill(SDL2pp::Rect(0, 0, screen.x, screen.y), color);
}
