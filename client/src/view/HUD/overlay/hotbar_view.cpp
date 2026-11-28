#include "hotbar_view.h"

#include <algorithm>
#include <memory>
#include <string>

#include "client/src/view/view_constants.h"

using Layout::SCREEN_MARGIN_PX;
using Layout::Hotbar::GAP_PX;
using Layout::Hotbar::ICON_PX;
using Layout::Hotbar::QUANTITY_MARGIN_PX;
using Layout::Hotbar::SLOT_PX;
using Layout::Hotbar::STAR_MARGIN_PX;
using Layout::Hotbar::STAR_PX;

HotbarView::HotbarView(Canvas &canvas, SDL2pp::Font &font,
		       const ItemCatalog &catalog, const HudCatalog &hud)
	: canvas(canvas)
	, catalog(catalog)
	, hud(hud)
	, font(font)
	, screen_width(0)
	, screen_height(0)
{
	for (std::size_t i = 0; i < INVENTORY_SLOTS; ++i)
		quantities.push_back(std::make_unique<TextLabel>(
			canvas, font, HudStyle::QUANTITY_TEXT,
			TextOutline{ HudStyle::QUANTITY_OUTLINE,
				     HudStyle::QUANTITY_OUTLINE_PX }));
}

void HotbarView::set_on_top(bool top)
{
	on_top = top;
}

int HotbarView::bar_height() const
{
	return SLOT_PX + 2 * HudStyle::BORDER_PX;
}

int HotbarView::bottom_y() const
{
	return screen_height - bar_height() - SCREEN_MARGIN_PX;
}

SDL2pp::Rect HotbarView::bar_rect() const
{
	int slots = static_cast<int>(INVENTORY_SLOTS);
	int w = slots * SLOT_PX + (slots - 1) * GAP_PX +
		2 * HudStyle::BORDER_PX;
	int y = on_top ? SCREEN_MARGIN_PX : bottom_y();
	return SDL2pp::Rect((screen_width - w) / 2, y, w, bar_height());
}

SDL2pp::Rect HotbarView::slot_rect(std::size_t index) const
{
	SDL2pp::Rect bar = bar_rect();
	int i = static_cast<int>(index);
	return SDL2pp::Rect(bar.x + HudStyle::BORDER_PX +
				    i * (SLOT_PX + GAP_PX),
			    bar.y + HudStyle::BORDER_PX, SLOT_PX, SLOT_PX);
}

SDL2pp::Rect HotbarView::icon_rect(const SDL2pp::Rect &cell,
				   const Sprite &icon) const
{
	int longest = std::max(icon.src.w, icon.src.h);
	int w = ICON_PX * icon.src.w / longest;
	int h = ICON_PX * icon.src.h / longest;
	return SDL2pp::Rect(cell.x + (cell.w - w) / 2,
			    cell.y + (cell.h - h) / 2, w, h);
}

SDL2pp::Rect HotbarView::selection_rect(const SDL2pp::Rect &cell) const
{
	int divider = SpriteSizes::Hud::SLOT_DIVIDER_PX;
	return SDL2pp::Rect(cell.x - divider, cell.y, cell.w + divider, cell.h);
}

// Only stacks show their quantity.
void HotbarView::update_quantities()
{
	for (std::size_t i = 0; i < inventory.size(); ++i) {
		uint16_t quantity = inventory.slot(i).quantity;
		quantities[i]->set_text(
			quantity > 1 ? std::to_string(quantity) : "");
	}
}

void HotbarView::draw_icon(const std::string &item_id, const SDL2pp::Rect &cell)
{
	if (!catalog.has_icon(item_id)) {
		return;
	}

	Sprite icon = catalog.icon(item_id);
	canvas.draw(Drawable(icon, icon_rect(cell, icon)));
}

void HotbarView::draw_quality(const InventorySlot &slot,
			      const SDL2pp::Rect &cell)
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

// Only for stacks
void HotbarView::draw_quantity(const InventorySlot &slot, std::size_t index,
			       const SDL2pp::Rect &cell)
{
	if (slot.quantity <= 1) {
		return;
	}

	TextLabel &label = *quantities[index];
	label.draw(cell.x + cell.w - label.width() - QUANTITY_MARGIN_PX,
		   cell.y + cell.h - label.height() - QUANTITY_MARGIN_PX);
}

// Icon, quality and quantity of the item in the slot, if it has one.
void HotbarView::draw_item(const InventorySlot &slot, std::size_t index,
			   const SDL2pp::Rect &cell)
{
	if (slot.empty()) {
		return;
	}
	draw_icon(slot.item_id, cell);
	draw_quality(slot, cell);
	draw_quantity(slot, index, cell);
}

void HotbarView::draw_selection(const SDL2pp::Rect &cell)
{
	hud.selected_slot().draw(canvas, selection_rect(cell));
}

void HotbarView::draw_slot(const InventorySlot &slot, std::size_t index,
			   bool selected)
{
	SDL2pp::Rect cell = slot_rect(index);
	canvas.draw(Drawable(hud.slot(), cell));
	draw_item(slot, index, cell);
	if (selected) {
		draw_selection(cell);
	}
}

void HotbarView::update(const WorldState &state, const SDL2pp::Point &screen)
{
	screen_width = screen.x;
	screen_height = screen.y;
	inventory = state.inventory();
	update_quantities();
}

void HotbarView::draw()
{
	hud.panel().draw(canvas, bar_rect());
	for (std::size_t i = 0; i < inventory.size(); ++i) {
		draw_slot(inventory.slot(i), i, i == inventory.get_selected());
	}
}
