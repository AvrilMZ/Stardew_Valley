#include "hud_layer.h"

#include "client/src/view/view_constants.h"

HudLayer::HudLayer(Canvas &canvas, FontManager &fonts, const ItemCatalog &items,
		   const HudCatalog &hud)
	: hotbar(canvas, fonts.get(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX),
		 items, hud)
	, clock(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX), hud)
	, gold(canvas, hud, clock)
	, vitals(canvas, hud)
	, chat(canvas, fonts.get(HudStyle::CHAT_FONT, HudStyle::CHAT_FONT_PX),
	       hud)
	, modal(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX),
		fonts.get(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX), hud)
{
}

// The clock goes before the gold, which is placed below it.
void HudLayer::update(const WorldState &state, const SDL2pp::Point &screen)
{
	hotbar.update(state, screen);
	clock.update(state, screen);
	gold.update(state, screen);
	vitals.update(state, screen);
	chat.update(state, screen);
	modal.update(state, screen);
}

void HudLayer::place_hotbar(int player_feet_on_screen)
{
	hotbar.set_on_top(player_feet_on_screen > hotbar.bottom_y());
}

std::optional<DialogAnswer> HudLayer::answer_at(int x, int y) const
{
	return modal.answer_at(x, y);
}

void HudLayer::draw()
{
	hotbar.draw();
	clock.draw();
	gold.draw();
	vitals.draw();
	chat.draw();
	modal.draw();
}
