#include "hotbar_view.h"

#include <memory>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"

using Layout::SCREEN_MARGIN_PX;
using Layout::Hotbar::GAP_PX;
using Layout::Hotbar::SLOT_PX;

HotbarView::HotbarView(Canvas &canvas, SDL2pp::Font &font,
		       const ItemCatalog &catalog, const HudCatalog &hud)
	: canvas(canvas)
	, hud(hud)
	, selected(0)
	, screen_width(0)
	, screen_height(0)
	, on_top(false)
	, hidden(false)
{
	for (std::size_t i = 0; i < INVENTORY_SLOTS; ++i) {
		slots.push_back(
			std::make_unique<SlotView>(canvas, font, catalog, hud));
	}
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
	int count = static_cast<int>(INVENTORY_SLOTS);
	int w = count * SLOT_PX + (count - 1) * GAP_PX +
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

SDL2pp::Rect HotbarView::selection_rect(const SDL2pp::Rect &cell) const
{
	int divider = SpriteSizes::Hud::SLOT_DIVIDER_PX;
	return SDL2pp::Rect(cell.x - divider, cell.y, cell.w + divider, cell.h);
}

void HotbarView::update(const WorldState &state, const SDL2pp::Point &screen)
{
	screen_width = screen.x;
	screen_height = screen.y;
	hidden = state.chest().is_open();
	const Inventory &inventory = state.inventory();
	selected = inventory.get_selected();
	for (std::size_t i = 0; i < inventory.size(); ++i) {
		slots[i]->update(inventory.slot(i));
	}
}

// The selection frame goes over the selected slot.
void HotbarView::draw()
{
	if (hidden) {
		return;
	}
	hud.panel().draw(canvas, bar_rect());
	for (std::size_t i = 0; i < slots.size(); ++i) {
		slots[i]->draw(slot_rect(i));
	}
	hud.selected_slot().draw(canvas, selection_rect(slot_rect(selected)));
}
