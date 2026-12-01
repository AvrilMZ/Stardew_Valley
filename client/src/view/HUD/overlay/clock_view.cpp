#include "clock_view.h"

#include <algorithm>
#include <string>

#include "client/src/view/sprite_layout.h"
#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/tiles.h"

namespace Hud = SpriteSizes::Hud;

using Layout::SCREEN_MARGIN_PX;
using Layout::Clock::DAY_LENGTH_MINUTES;
using Layout::Clock::DAY_START_MINUTES;
using Layout::Clock::HAND_START_DEG;
using Layout::Clock::HAND_SWEEP_DEG;

ClockView::ClockView(Canvas &canvas, SDL2pp::Font &font, const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, font(font)
	, day_label(canvas, font, HudStyle::TEXT)
	, time_label(canvas, font, HudStyle::TEXT)
	, screen_width(0)
{
}

SDL2pp::Rect ClockView::area() const
{
	SDL2pp::Rect clock = Tiles::place_at(hud.clock(), 0, SCREEN_MARGIN_PX);
	clock.x = screen_width - clock.w - SCREEN_MARGIN_PX;
	return clock;
}

// Where `part` is on screen, for a sprite drawn at `outer`.
SDL2pp::Rect ClockView::inside(const SDL2pp::Rect &outer,
			       const SpriteSizes::SheetRect &part) const
{
	return SDL2pp::Rect(outer.x + part.x * Tiles::SCALE,
			    outer.y + part.y * Tiles::SCALE,
			    part.w * Tiles::SCALE, part.h * Tiles::SCALE);
}

double ClockView::hand_angle(const GameTime &time) const
{
	int minutes = time.hour * 60 + time.minute;
	if (minutes < DAY_START_MINUTES)
		minutes += 24 * 60;

	double progress = static_cast<double>(minutes - DAY_START_MINUTES) /
			  DAY_LENGTH_MINUTES;
	progress = std::clamp(progress, 0.0, 1.0);
	return HAND_START_DEG + HAND_SWEEP_DEG * progress;
}

bool ClockView::fits(const std::string &text, const SDL2pp::Rect &band) const
{
	return font.GetSizeText(text).x <= band.w;
}

std::string ClockView::time_text(const GameTime &time,
				 const std::string &gap) const
{
	int hour = time.hour % 24;
	int shown_hour = hour % 12 == 0 ? 12 : hour % 12;
	std::string minutes = std::to_string(time.minute);
	if (minutes.size() < 2) {
		minutes = "0" + minutes;
	}
	std::string suffix = hour < 12 ? "am" : "pm";
	return std::to_string(shown_hour) + ":" + minutes + gap + suffix;
}

std::string ClockView::shown_time(const GameTime &time,
				  const SDL2pp::Rect &band) const
{
	std::string spaced = time_text(time, " ");
	if (fits(spaced, band)) {
		return spaced;
	}
	return time_text(time, "");
}

// The weekday repeats every 7 days, starting on day 1. The number shown is the
// day of the month, so it goes back to 1 after DAYS_PER_MONTH.
std::string ClockView::day_text(const GameTime &time) const
{
	std::size_t weekday = (time.day + 6) % HudStyle::WEEKDAYS.size();
	uint32_t day_of_month = (time.day - 1) % HudStyle::DAYS_PER_MONTH + 1;
	return HudStyle::WEEKDAYS[weekday] + " " + std::to_string(day_of_month);
}

void ClockView::update_labels()
{
	SDL2pp::Rect time_band = inside(area(), Hud::CLOCK_TIME_BAND);
	day_label.set_text(day_text(current_time));
	time_label.set_text(shown_time(current_time, time_band));
}

void ClockView::draw_centered(TextLabel &label, const SDL2pp::Rect &band)
{
	label.draw(band.x + (band.w - label.width()) / 2,
		   band.y + (band.h - label.height()) / 2);
}

void ClockView::draw_hand(const SDL2pp::Rect &clock)
{
	Sprite hand = hud.clock_hand();
	SDL2pp::Point origin = Tiles::scaled(Hud::CLOCK_HAND_ORIGIN);
	SDL2pp::Point pivot = Tiles::scaled(Hud::CLOCK_HAND_PIVOT);

	Drawable item(hand, Tiles::place_at(hand, clock.x + pivot.x - origin.x,
					    clock.y + pivot.y - origin.y));
	item.angle = hand_angle(current_time);
	item.pivot = origin;
	canvas.draw(item);
}

void ClockView::update(const WorldState &state, const SDL2pp::Point &screen)
{
	screen_width = screen.x;
	current_time = state.get_game_time();
	update_labels();
}

void ClockView::draw()
{
	SDL2pp::Rect clock = area();
	canvas.draw(Drawable(hud.clock(), clock));
	draw_hand(clock);
	draw_centered(day_label, inside(clock, Hud::CLOCK_DATE_BAND));
	draw_centered(time_label, inside(clock, Hud::CLOCK_TIME_BAND));
}
