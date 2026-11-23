#include "status_view.h"

#include <algorithm>
#include <string>

#include "client/src/asset_paths.h"
#include "client/src/view/sprite_layout.h"
#include "client/src/view/view_constants.h"

namespace Hud = SpriteSizes::Hud;

using Layout::SCREEN_MARGIN_PX;
using Layout::Clock::DAY_LENGTH_MINUTES;
using Layout::Clock::DAY_START_MINUTES;
using Layout::Clock::HAND_START_DEG;
using Layout::Clock::HAND_SWEEP_DEG;

StatusView::StatusView(Canvas &canvas, const HudCatalog &hud, int screen_w)
	: canvas(canvas)
	, hud(hud)
	, font(AssetPaths::getAssetsPath(HudStyle::FONT), HudStyle::FONT_PX)
	, day_label(canvas, font, HudStyle::TEXT)
	, time_label(canvas, font, HudStyle::TEXT)
	, screen_width(screen_w)
{
}

void StatusView::set_screen_width(int screen_w)
{
	screen_width = screen_w;
}

SDL2pp::Point StatusView::scaled(const SpriteSizes::SheetPoint &point) const
{
	return SDL2pp::Point(point.x * Tiles::SCALE, point.y * Tiles::SCALE);
}

SDL2pp::Rect StatusView::clock_rect() const
{
	SDL2pp::Rect clock = Tiles::place_at(hud.clock(), 0, SCREEN_MARGIN_PX);
	clock.x = screen_width - clock.w - SCREEN_MARGIN_PX;
	return clock;
}

// Where `part` is on screen, for a sprite drawn at `outer`.
SDL2pp::Rect StatusView::inside(const SDL2pp::Rect &outer,
				const SpriteSizes::SheetRect &part) const
{
	return SDL2pp::Rect(outer.x + part.x * Tiles::SCALE,
			    outer.y + part.y * Tiles::SCALE,
			    part.w * Tiles::SCALE, part.h * Tiles::SCALE);
}

SDL2pp::Rect StatusView::money_rect(const SDL2pp::Rect &clock) const
{
	SDL2pp::Point offset = scaled(Hud::MONEY_BOX_OFFSET);
	return Tiles::place_at(hud.money_box(), clock.x + offset.x,
			       clock.y + offset.y);
}

double StatusView::hand_angle(const GameTime &time) const
{
	int minutes = time.hour * 60 + time.minute;
	if (minutes < DAY_START_MINUTES)
		minutes += 24 * 60;

	double progress = static_cast<double>(minutes - DAY_START_MINUTES) /
			  DAY_LENGTH_MINUTES;
	progress = std::clamp(progress, 0.0, 1.0);
	return HAND_START_DEG + HAND_SWEEP_DEG * progress;
}

bool StatusView::fits(const std::string &text, const SDL2pp::Rect &area) const
{
	return font.GetSizeText(text).x <= area.w;
}

std::string StatusView::time_text(const GameTime &time,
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

std::string StatusView::shown_time(const GameTime &time,
				   const SDL2pp::Rect &band) const
{
	std::string spaced = time_text(time, " ");
	if (fits(spaced, band)) {
		return spaced;
	}
	return time_text(time, "");
}

// The weekday repeats every 7 days, starting on day 1.
std::string StatusView::day_text(const GameTime &time) const
{
	std::size_t weekday = (time.day + 6) % HudStyle::WEEKDAYS.size();
	return HudStyle::WEEKDAYS[weekday] + " " + std::to_string(time.day);
}

void StatusView::draw_centered(TextLabel &label, const SDL2pp::Rect &area)
{
	label.draw(area.x + (area.w - label.width()) / 2,
		   area.y + (area.h - label.height()) / 2);
}

void StatusView::draw_hand(const GameTime &time, const SDL2pp::Rect &clock)
{
	Sprite hand = hud.clock_hand();
	SDL2pp::Point origin = scaled(Hud::CLOCK_HAND_ORIGIN);
	SDL2pp::Point pivot = scaled(Hud::CLOCK_HAND_PIVOT);

	Drawable item(hand, Tiles::place_at(hand, clock.x + pivot.x - origin.x,
					    clock.y + pivot.y - origin.y));
	item.angle = hand_angle(time);
	item.pivot = origin;
	canvas.draw(item);
}

void StatusView::draw_money_digit(int digit, int cell,
				  const SDL2pp::Rect &money)
{
	Sprite sprite = hud.money_digit(digit);
	SDL2pp::Point first = scaled(Hud::MONEY_FIRST_CELL);
	int step = Hud::MONEY_CELL_STEP * Tiles::SCALE;

	Drawable item(sprite,
		      Tiles::place_at(sprite, money.x + first.x + cell * step,
				      money.y + first.y));
	item.tint = HudStyle::TEXT;
	canvas.draw(item);
}

void StatusView::draw_gold(uint32_t gold, const SDL2pp::Rect &money)
{
	std::string text = std::to_string(gold);
	int first_cell = Hud::MONEY_CELLS - static_cast<int>(text.size());
	for (int cell = std::max(first_cell, 0); cell < Hud::MONEY_CELLS;
	     ++cell)
		draw_money_digit(text[cell - first_cell] - '0', cell, money);
}

void StatusView::draw_clock(const GameTime &time, const SDL2pp::Rect &clock)
{
	canvas.draw(Drawable(hud.clock(), clock));
	draw_hand(time, clock);

	SDL2pp::Rect date_band = inside(clock, Hud::CLOCK_DATE_BAND);
	SDL2pp::Rect time_band = inside(clock, Hud::CLOCK_TIME_BAND);
	day_label.set_text(day_text(time));
	time_label.set_text(shown_time(time, time_band));
	draw_centered(day_label, date_band);
	draw_centered(time_label, time_band);
}

void StatusView::draw_money(uint32_t gold, const SDL2pp::Rect &clock)
{
	SDL2pp::Rect money = money_rect(clock);
	canvas.draw(Drawable(hud.money_box(), money));
	draw_gold(gold, money);
}

void StatusView::draw(const GameTime &time, const PlayerStats &stats)
{
	SDL2pp::Rect clock = clock_rect();
	draw_clock(time, clock);
	draw_money(stats.gold, clock);
}
