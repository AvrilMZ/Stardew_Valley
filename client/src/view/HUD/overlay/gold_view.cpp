#include "gold_view.h"

#include <algorithm>
#include <string>

#include "client/src/view/sprite_layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/tiles.h"

namespace Hud = SpriteSizes::Hud;

GoldView::GoldView(Canvas &canvas, const HudCatalog &hud,
		   const ClockView &clock)
	: canvas(canvas)
	, hud(hud)
	, clock(clock)
{
}

SDL2pp::Rect GoldView::money_rect() const
{
	SDL2pp::Rect clock_area = clock.area();
	SDL2pp::Point offset = Tiles::scaled(Hud::MONEY_BOX_OFFSET);
	return Tiles::place_at(hud.money_box(), clock_area.x + offset.x,
			       clock_area.y + offset.y);
}

void GoldView::draw_digit(int digit, int cell, const SDL2pp::Rect &money)
{
	Sprite sprite = hud.money_digit(digit);
	SDL2pp::Point first = Tiles::scaled(Hud::MONEY_FIRST_CELL);
	int step = Hud::MONEY_CELL_STEP * Tiles::SCALE;

	Drawable item(sprite,
		      Tiles::place_at(sprite, money.x + first.x + cell * step,
				      money.y + first.y));
	item.tint = HudStyle::TEXT;
	canvas.draw(item);
}

void GoldView::draw_digits(const SDL2pp::Rect &money)
{
	std::string text = std::to_string(current_gold);
	int first_cell = Hud::MONEY_CELLS - static_cast<int>(text.size());
	for (int cell = std::max(first_cell, 0); cell < Hud::MONEY_CELLS;
	     ++cell)
		draw_digit(text[cell - first_cell] - '0', cell, money);
}

// The position comes from the clock, so the screen is not needed.
void GoldView::update(const WorldState &state, const SDL2pp::Point &)
{
	current_gold = state.get_stats().gold;
}

void GoldView::draw()
{
	SDL2pp::Rect money = money_rect();
	canvas.draw(Drawable(hud.money_box(), money));
	draw_digits(money);
}
