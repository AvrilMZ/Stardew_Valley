#include "hud_catalog.h"

#include <string>

#include "client/src/view/sprite_layout.h"
#include "client/src/view/constants/sheets.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"

namespace Hud = SpriteSizes::Hud;

HudCatalog::HudCatalog(SpriteFactory &factory)
	: factory(factory)
{
}

Sprite HudCatalog::cut(const std::string &sheet,
		       const SpriteSizes::SheetRect &rect) const
{
	return factory.from_rect(sheet,
				 SDL2pp::Rect(rect.x, rect.y, rect.w, rect.h));
}

NineSlice HudCatalog::panel() const
{
	return NineSlice(cut(Sheets::HUD_PANELS, Hud::PANEL),
			 Hud::PANEL_CORNER_PX);
}

NineSlice HudCatalog::small_panel() const
{
	return NineSlice(cut(Sheets::HUD_PANELS, Hud::PANEL),
			 Hud::PANEL_CORNER_PX, Hud::SMALL_PANEL_SCALE);
}

Sprite HudCatalog::slot() const
{
	return cut(Sheets::HUD_SLOTS, Hud::SLOT);
}

NineSlice HudCatalog::selected_slot() const
{
	return NineSlice(cut(Sheets::HUD_SLOTS, Hud::SELECTED_SLOT),
			 Hud::SELECTED_SLOT_CORNER_PX, 1);
}

bool HudCatalog::has_quality_star(Quality quality) const
{
	return quality != Quality::BASE;
}

Sprite HudCatalog::quality_star(Quality quality) const
{
	int index = static_cast<int>(quality) - 1;
	int size = HudStyle::QUALITY_STAR_PX;
	return cut(Sheets::QUALITY_STARS, { index * size, 0, size, size });
}

Sprite HudCatalog::clock() const
{
	return cut(Sheets::HUD_PANELS, Hud::CLOCK);
}

Sprite HudCatalog::clock_hand() const
{
	return cut(Sheets::HUD_PANELS, Hud::CLOCK_HAND);
}

Sprite HudCatalog::money_box() const
{
	return cut(Sheets::HUD_PANELS, Hud::MONEY_BOX);
}

Sprite HudCatalog::money_digit(int digit) const
{
	SpriteSizes::SheetRect rect = Hud::MONEY_DIGIT;
	rect.y -= digit * rect.h;
	return cut(Sheets::HUD_PANELS, rect);
}

Sprite HudCatalog::health_bar() const
{
	return cut(Sheets::HUD_PANELS, Hud::HEALTH_BAR);
}

Sprite HudCatalog::energy_bar() const
{
	return cut(Sheets::HUD_PANELS, Hud::ENERGY_BAR);
}

Sprite HudCatalog::ok_button() const
{
	return cut(Sheets::HUD_PANELS, Hud::OK_BUTTON);
}

Sprite HudCatalog::cancel_button() const
{
	return cut(Sheets::HUD_PANELS, Hud::CANCEL_BUTTON);
}

Sprite HudCatalog::copy_button() const
{
	return cut(Sheets::HUD_PANELS, Hud::COPY_BUTTON);
}

Sprite HudCatalog::coin(int frame) const
{
	return cut(Sheets::COINS.at(frame), SpriteSizes::Coin::FRAME);
}

Sprite HudCatalog::check() const
{
	return cut(Sheets::CHECK, Hud::CHECK);
}

Sprite HudCatalog::point_icon(PointOfInterestKind kind) const
{
	const SpriteSizes::WorldMap::PointIcon &icon =
		SpriteSizes::WorldMap::POINT_ICONS.at(kind);
	return cut(icon.sheet, icon.rect);
}

NineSlice HudCatalog::chat_history_box() const
{
	return NineSlice(cut(Sheets::CHAT, SpriteSizes::Chat::HISTORY_BOX),
			 SpriteSizes::Chat::CORNER_PX);
}

NineSlice HudCatalog::chat_input_box() const
{
	return NineSlice(cut(Sheets::CHAT, SpriteSizes::Chat::INPUT_BOX),
			 SpriteSizes::Chat::CORNER_PX);
}
