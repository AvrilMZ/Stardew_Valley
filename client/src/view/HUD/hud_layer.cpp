#include "hud_layer.h"

#include <string>

#include "client/src/view/constants/style.h"

HudLayer::HudLayer(Canvas &canvas, FontManager &fonts, const ItemCatalog &items,
		   const HudCatalog &hud, const EnemyCatalog &enemies,
		   const MapCatalog &maps, const DecorationCatalog &decorations)
	: hotbar(canvas, fonts.get(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX),
		 items, hud)
	, clock(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX), hud)
	, gold(canvas, hud, clock)
	, vitals(canvas, hud)
	, chat(canvas, fonts.get(HudStyle::CHAT_FONT, HudStyle::CHAT_FONT_PX),
	       hud)
	, gold_popup(canvas,
		     fonts.get(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX), hud)
	, name_tag(canvas,
		   fonts.get(HudStyle::CHAT_FONT, HudStyle::CHAT_FONT_PX))
	, community(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX),
		    fonts.get(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX), hud,
		    items, enemies)
	, menu(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX), hud)
	, settings(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX), hud)
	, chest(canvas, fonts.get(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX),
		items, hud)
	, world_map(canvas,
		    fonts.get(HudStyle::CHAT_FONT, HudStyle::CHAT_FONT_PX), hud,
		    maps, decorations)
	, modal(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX),
		fonts.get(HudStyle::FONT, HudStyle::QUANTITY_FONT_PX), hud)
	, sleep(canvas, fonts.get(HudStyle::FONT, HudStyle::FONT_PX))
{
}

void HudLayer::set_world_map(const WorldMapState &state)
{
	world_map.set_previews(state);
}

// The clock goes before the gold, which is placed below it.
void HudLayer::update(const WorldState &state, const SDL2pp::Point &screen,
		      uint64_t it)
{
	hotbar.update(state, screen);
	clock.update(state, screen);
	gold.update(state, screen);
	vitals.update(state, screen);
	chat.update(state, screen);
	gold_popup.update(state, it);
	community.update(state, screen);
	menu.update(state, screen);
	settings.update(state, screen);
	chest.update(state, screen);
	world_map.update(state, screen);
	modal.update(state, screen);
	sleep.update(state, screen);
}

void HudLayer::place_hotbar(int player_feet_on_screen)
{
	hotbar.set_on_top(player_feet_on_screen > hotbar.bottom_y());
}

void HudLayer::place_gold_popup(const SDL2pp::Point &player_head_on_screen)
{
	gold_popup.set_head(player_head_on_screen);
}

void HudLayer::show_name_tag(const std::string &name,
			     const SDL2pp::Point &head_on_screen)
{
	name_tag.show(name, head_on_screen);
}

void HudLayer::hide_name_tag()
{
	name_tag.hide();
}

void HudLayer::hover_world_map(const SDL2pp::Point &mouse)
{
	world_map.hover(mouse);
}

std::optional<DialogAnswer> HudLayer::answer_at(int x, int y) const
{
	return modal.answer_at(x, y);
}

std::optional<std::string> HudLayer::claim_at(int x, int y) const
{
	return community.claim_at(x, y);
}

std::optional<MenuOption> HudLayer::option_at(int x, int y) const
{
	return menu.option_at(x, y);
}

std::optional<SettingsButton> HudLayer::settings_button_at(int x, int y) const
{
	return settings.button_at(x, y);
}

std::optional<ChestSlot> HudLayer::chest_slot_at(int x, int y) const
{
	return chest.slot_at(x, y);
}

bool HudLayer::chest_ok_at(int x, int y) const
{
	return chest.ok_at(x, y);
}

void HudLayer::draw()
{
	hotbar.draw();
	clock.draw();
	gold.draw();
	vitals.draw();
	chat.draw();
	gold_popup.draw();
	name_tag.draw();
	community.draw();
	menu.draw();
	settings.draw();
	chest.draw();
	world_map.draw();
	modal.draw();
	sleep.draw();
}
