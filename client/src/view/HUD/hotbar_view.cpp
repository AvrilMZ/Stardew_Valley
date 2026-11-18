#include "hotbar_view.h"

#include <memory>
#include <string>

#include "client/src/asset_paths.h"
#include "client/src/view/view_constants.h"

using Layout::SCREEN_MARGIN_PX;
using Layout::Hotbar::GAP_PX;
using Layout::Hotbar::ICON_PX;
using Layout::Hotbar::QUANTITY_MARGIN_PX;
using Layout::Hotbar::SLOT_PX;
using Layout::Hotbar::STAR_MARGIN_PX;
using Layout::Hotbar::STAR_PX;

HotbarView::HotbarView(SDL2pp::Renderer &sdl_renderer,
		       const ItemCatalog &catalog, const HudCatalog &hud,
		       int screen_w, int screen_h)
	: renderer(sdl_renderer)
	, catalog(catalog)
	, hud(hud)
	, font(AssetPaths::getAssetsPath(HudStyle::FONT), HudStyle::FONT_PX)
	, screen_width(screen_w)
	, screen_height(screen_h)
{
	for (std::size_t i = 0; i < INVENTORY_SLOTS; ++i)
		quantities.push_back(std::make_unique<TextLabel>(
			renderer, font, HudStyle::TEXT));
}

void HotbarView::set_screen_size(int screen_w, int screen_h)
{
	screen_width = screen_w;
	screen_height = screen_h;
}

void HotbarView::draw(const Inventory &inventory)
{
	hud.panel().draw(renderer, bar_rect());
	for (std::size_t i = 0; i < inventory.size(); ++i)
		draw_slot(inventory.slot(i), i, i == inventory.get_selected());
}

SDL2pp::Rect HotbarView::bar_rect() const
{
	int slots = static_cast<int>(INVENTORY_SLOTS);
	int w = slots * SLOT_PX + (slots - 1) * GAP_PX +
		2 * HudStyle::BORDER_PX;
	int h = SLOT_PX + 2 * HudStyle::BORDER_PX;
	return SDL2pp::Rect((screen_width - w) / 2,
			    screen_height - h - SCREEN_MARGIN_PX, w, h);
}

SDL2pp::Rect HotbarView::slot_rect(std::size_t index) const
{
	SDL2pp::Rect bar = bar_rect();
	int i = static_cast<int>(index);
	return SDL2pp::Rect(bar.x + HudStyle::BORDER_PX +
				    i * (SLOT_PX + GAP_PX),
			    bar.y + HudStyle::BORDER_PX, SLOT_PX, SLOT_PX);
}

SDL2pp::Rect HotbarView::icon_rect(const SDL2pp::Rect &cell) const
{
	return SDL2pp::Rect(cell.x + (cell.w - ICON_PX) / 2,
			    cell.y + (cell.h - ICON_PX) / 2, ICON_PX, ICON_PX);
}

SDL2pp::Rect HotbarView::selection_rect(const SDL2pp::Rect &cell) const
{
	int divider = SpriteSizes::Hud::SLOT_DIVIDER_PX;
	return SDL2pp::Rect(cell.x - divider, cell.y, cell.w + divider, cell.h);
}

void HotbarView::draw_slot(const InventorySlot &slot, std::size_t index,
			   bool selected)
{
	SDL2pp::Rect cell = slot_rect(index);

	Sprite frame = hud.slot();
	renderer.Copy(frame.texture.get(), frame.src, cell);

	if (!slot.empty()) {
		draw_icon(slot.item_id, cell);
		draw_quality(slot, cell);
		draw_quantity(slot, index, cell);
	}

	if (selected)
		hud.selected_slot().draw(renderer, selection_rect(cell));
}

void HotbarView::draw_quality(const InventorySlot &slot,
			      const SDL2pp::Rect &cell)
{
	if (!hud.has_quality_star(slot.quality))
		return;

	Sprite star = hud.quality_star(slot.quality);
	SDL2pp::Rect dst(cell.x + STAR_MARGIN_PX,
			 cell.y + cell.h - STAR_PX - STAR_MARGIN_PX, STAR_PX,
			 STAR_PX);
	renderer.Copy(star.texture.get(), star.src, dst);
}

// Only for stacks
void HotbarView::draw_quantity(const InventorySlot &slot, std::size_t index,
			       const SDL2pp::Rect &cell)
{
	TextLabel &label = *quantities[index];
	if (slot.quantity <= 1) {
		label.set_text("");
		return;
	}

	std::string text = std::to_string(slot.quantity);
	label.set_text(text);
	int text_w = static_cast<int>(text.size()) * HudStyle::FONT_PX;
	label.draw(cell.x + cell.w - text_w - QUANTITY_MARGIN_PX,
		   cell.y + cell.h - HudStyle::FONT_PX - QUANTITY_MARGIN_PX);
}

void HotbarView::draw_icon(const std::string &item_id, const SDL2pp::Rect &cell)
{
	if (!catalog.has_icon(item_id))
		return;

	Sprite icon = catalog.icon(item_id);
	renderer.Copy(icon.texture.get(), icon.src, icon_rect(cell));
}
