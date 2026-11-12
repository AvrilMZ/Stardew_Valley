#include "status_view.h"

#include <algorithm>
#include <string>

#include "client/src/asset_paths.h"
#include "client/src/view/view_constants.h"

inline const std::string DAY_LABEL = "Day ";

namespace Hud = SpriteSizes::Hud;

using Layout::SCREEN_MARGIN_PX;
using Layout::Clock::DAY_LENGTH_MINUTES;
using Layout::Clock::DAY_START_MINUTES;
using Layout::Clock::HAND_START_DEG;
using Layout::Clock::HAND_SWEEP_DEG;

StatusView::StatusView(SDL2pp::Renderer &sdl_renderer, const HudCatalog &hud,
		       int screen_w)
	: renderer(sdl_renderer)
	, hud(hud)
	, font(AssetPaths::getAssetsPath(HudStyle::FONT), HudStyle::FONT_PX)
	, day_label(renderer, font, HudStyle::TEXT)
	, time_label(renderer, font, HudStyle::TEXT)
	, screen_width(screen_w)
{
}

void StatusView::set_screen_width(int screen_w)
{
	screen_width = screen_w;
}

SDL2pp::Rect StatusView::clock_rect() const
{
	int w = Hud::CLOCK.w * Tiles::SCALE;
	int h = Hud::CLOCK.h * Tiles::SCALE;
	return SDL2pp::Rect(screen_width - w - SCREEN_MARGIN_PX,
			    SCREEN_MARGIN_PX, w, h);
}

SDL2pp::Rect StatusView::money_rect() const
{
	SDL2pp::Rect clock = clock_rect();
	return SDL2pp::Rect(clock.x + Hud::MONEY_BOX_OFFSET.x * Tiles::SCALE,
			    clock.y + Hud::MONEY_BOX_OFFSET.y * Tiles::SCALE,
			    Hud::MONEY_BOX.w * Tiles::SCALE,
			    Hud::MONEY_BOX.h * Tiles::SCALE);
}

SDL2pp::Rect StatusView::inside(const SDL2pp::Rect &outer,
				const SpriteSizes::SheetRect &part) const
{
	return SDL2pp::Rect(outer.x + part.x * Tiles::SCALE,
			    outer.y + part.y * Tiles::SCALE,
			    part.w * Tiles::SCALE, part.h * Tiles::SCALE);
}

double StatusView::hand_angle(const GameTime &game_time) const
{
	int minutes = game_time.hour * 60 + game_time.minute;
	if (minutes < DAY_START_MINUTES)
		minutes += 24 * 60;

	double progress = static_cast<double>(minutes - DAY_START_MINUTES) /
			  DAY_LENGTH_MINUTES;
	progress = std::clamp(progress, 0.0, 1.0);
	return HAND_START_DEG + HAND_SWEEP_DEG * progress;
}

void StatusView::draw_centered(TextLabel &label, const SDL2pp::Rect &area)
{
	label.draw(area.x + (area.w - label.width()) / 2,
		   area.y + (area.h - label.height()) / 2);
}

void StatusView::draw_hand(const GameTime &game_time, const SDL2pp::Rect &clock)
{
	Sprite hand = hud.clock_hand();
	SDL2pp::Point origin(Hud::CLOCK_HAND_ORIGIN.x * Tiles::SCALE,
			     Hud::CLOCK_HAND_ORIGIN.y * Tiles::SCALE);
	int pivot_x = clock.x + Hud::CLOCK_HAND_PIVOT.x * Tiles::SCALE;
	int pivot_y = clock.y + Hud::CLOCK_HAND_PIVOT.y * Tiles::SCALE;

	SDL2pp::Rect dst(pivot_x - origin.x, pivot_y - origin.y,
			 hand.src.w * Tiles::SCALE, hand.src.h * Tiles::SCALE);
	renderer.Copy(hand.texture.get(), hand.src, dst, hand_angle(game_time),
		      origin);
}

void StatusView::draw_money_digit(int digit, int cell,
				  const SDL2pp::Rect &money)
{
	Sprite sprite = hud.money_digit(digit);
	int x = Hud::MONEY_FIRST_CELL.x + cell * Hud::MONEY_CELL_STEP;
	int y = Hud::MONEY_FIRST_CELL.y;
	SDL2pp::Rect dst(money.x + x * Tiles::SCALE, money.y + y * Tiles::SCALE,
			 sprite.src.w * Tiles::SCALE,
			 sprite.src.h * Tiles::SCALE);
	renderer.Copy(sprite.texture.get(), sprite.src, dst);
}

void StatusView::draw_gold(uint32_t gold, const SDL2pp::Rect &money)
{
	std::string text = std::to_string(gold);
	int first_cell = Hud::MONEY_CELLS - static_cast<int>(text.size());

	SDL2pp::Texture &sheet = hud.money_digit(0).texture.get();
	sheet.SetColorMod(HudStyle::TEXT.r, HudStyle::TEXT.g, HudStyle::TEXT.b);
	for (int cell = std::max(first_cell, 0); cell < Hud::MONEY_CELLS;
	     ++cell)
		draw_money_digit(text[cell - first_cell] - '0', cell, money);
	sheet.SetColorMod(255, 255, 255);
}

void StatusView::draw(const GameTime &game_time, const PlayerStats &stats)
{
	std::string minutes = std::to_string(game_time.minute);
	if (minutes.size() < 2)
		minutes = "0" + minutes;

	day_label.set_text(DAY_LABEL + std::to_string(game_time.day));
	time_label.set_text(std::to_string(game_time.hour) + ":" + minutes);

	SDL2pp::Rect clock = clock_rect();
	Sprite clock_sprite = hud.clock();
	renderer.Copy(clock_sprite.texture.get(), clock_sprite.src, clock);
	draw_hand(game_time, clock);
	draw_centered(day_label, inside(clock, Hud::CLOCK_DATE_BAND));
	draw_centered(time_label, inside(clock, Hud::CLOCK_TIME_BAND));

	SDL2pp::Rect money = money_rect();
	Sprite money_sprite = hud.money_box();
	renderer.Copy(money_sprite.texture.get(), money_sprite.src, money);
	draw_gold(stats.gold, money);
}
