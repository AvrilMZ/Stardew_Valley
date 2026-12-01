#include "slot_view.h"

#include <algorithm>
#include <string>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/tiles.h"

using Layout::Hotbar::ICON_PX;
using Layout::Hotbar::QUANTITY_MARGIN_PX;
using Layout::Hotbar::STAR_MARGIN_PX;
using Layout::Hotbar::STAR_PX;

SlotView::SlotView(Canvas &canvas, SDL2pp::Font &font,
		   const ItemCatalog &catalog, const HudCatalog &hud)
	: canvas(canvas)
	, catalog(catalog)
	, hud(hud)
	, quantity(canvas, font, HudStyle::QUANTITY_TEXT,
		   TextOutline{ HudStyle::QUANTITY_OUTLINE,
				HudStyle::QUANTITY_OUTLINE_PX })
{
}

SDL2pp::Rect SlotView::icon_rect(const SDL2pp::Rect &cell,
				 const Sprite &icon) const
{
	int longest = std::max(icon.src.w, icon.src.h);
	// Never bigger than the pixel scale of the game, so a small sprite
	// (like a piece of coal) keeps its size instead of filling the slot.
	int size = std::min(ICON_PX, longest * Tiles::SCALE);
	int w = size * icon.src.w / longest;
	int h = size * icon.src.h / longest;
	return SDL2pp::Rect(cell.x + (cell.w - w) / 2,
			    cell.y + (cell.h - h) / 2, w, h);
}

void SlotView::draw_icon(const SDL2pp::Rect &cell)
{
	if (!catalog.has_icon(slot.item_id)) {
		return;
	}
	Sprite icon = catalog.icon(slot.item_id);
	canvas.draw(Drawable(icon, icon_rect(cell, icon)));
}

void SlotView::draw_quality(const SDL2pp::Rect &cell)
{
	if (!hud.has_quality_star(slot.quality)) {
		return;
	}
	Sprite star = hud.quality_star(slot.quality);
	SDL2pp::Rect dst(cell.x + STAR_MARGIN_PX,
			 cell.y + cell.h - STAR_PX - STAR_MARGIN_PX, STAR_PX,
			 STAR_PX);
	canvas.draw(Drawable(star, dst));
}

// Empty text for a single item: only stacks show it.
void SlotView::draw_quantity(const SDL2pp::Rect &cell)
{
	quantity.draw(cell.x + cell.w - quantity.width() - QUANTITY_MARGIN_PX,
		      cell.y + cell.h - quantity.height() - QUANTITY_MARGIN_PX);
}

// set_text does nothing if the quantity didn't change.
void SlotView::update(const InventorySlot &new_slot)
{
	slot = new_slot;
	quantity.set_text(slot.quantity > 1 ? std::to_string(slot.quantity) :
					      "");
}

void SlotView::draw(const SDL2pp::Rect &cell)
{
	canvas.draw(Drawable(hud.slot(), cell));
	if (slot.empty()) {
		return;
	}
	draw_icon(cell);
	draw_quality(cell);
	draw_quantity(cell);
}
