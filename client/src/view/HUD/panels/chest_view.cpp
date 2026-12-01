#include "chest_view.h"

#include "client/src/view/view_constants.h"

using Layout::Chest::COLUMNS;
using Layout::Chest::GAP_PX;
using Layout::Chest::PADDING_PX;
using Layout::Chest::SLOT_PX;

ChestView::ChestView(Canvas &canvas, SDL2pp::Font &title_font,
		     SDL2pp::Font &quantity_font, const ItemCatalog &catalog,
		     const HudCatalog &hud)
	: canvas(canvas)
	, quantity_font(quantity_font)
	, catalog(catalog)
	, hud(hud)
	, title(canvas, title_font, HudStyle::TEXT)
	, shown(false)
	, screen(0, 0)
{
	title.set_text(ChestText::TITLE);
	for (std::size_t i = 0; i < INVENTORY_SLOTS; ++i) {
		inventory_slots.push_back(std::make_unique<SlotView>(
			canvas, quantity_font, catalog, hud));
	}
}

void ChestView::grow_chest_slots(std::size_t size)
{
	while (chest_slots.size() < size) {
		chest_slots.push_back(std::make_unique<SlotView>(
			canvas, quantity_font, catalog, hud));
	}
}

int ChestView::chest_rows() const
{
	int slots = static_cast<int>(chest_slots.size());
	return (slots + COLUMNS - 1) / COLUMNS;
}

// Title, the chest's rows and the inventory row, with a gap between them.
SDL2pp::Rect ChestView::panel_rect() const
{
	int w = COLUMNS * SLOT_PX + 2 * PADDING_PX;
	int h = title.height() + GAP_PX + chest_rows() * SLOT_PX + GAP_PX +
		SLOT_PX + 2 * PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

int ChestView::chest_top(const SDL2pp::Rect &panel) const
{
	return panel.y + PADDING_PX + title.height() + GAP_PX;
}

SDL2pp::Rect ChestView::chest_slot_rect(const SDL2pp::Rect &panel,
					std::size_t index) const
{
	int i = static_cast<int>(index);
	return SDL2pp::Rect(panel.x + PADDING_PX + (i % COLUMNS) * SLOT_PX,
			    chest_top(panel) + (i / COLUMNS) * SLOT_PX, SLOT_PX,
			    SLOT_PX);
}

SDL2pp::Rect ChestView::inventory_slot_rect(const SDL2pp::Rect &panel,
					    std::size_t index) const
{
	int row_w = static_cast<int>(INVENTORY_SLOTS) * SLOT_PX;
	int x = panel.x + (panel.w - row_w) / 2;
	int y = chest_top(panel) + chest_rows() * SLOT_PX + GAP_PX;
	return SDL2pp::Rect(x + static_cast<int>(index) * SLOT_PX, y, SLOT_PX,
			    SLOT_PX);
}

void ChestView::update(const WorldState &state,
		       const SDL2pp::Point &screen_size)
{
	screen = screen_size;
	const ChestState &chest = state.chest();
	shown = chest.is_open();
	if (!shown) {
		return;
	}
	grow_chest_slots(chest.size());
	for (std::size_t i = 0; i < chest.size(); ++i) {
		chest_slots[i]->update(chest.slot(i));
	}
	const Inventory &inventory = state.inventory();
	for (std::size_t i = 0; i < inventory.size(); ++i) {
		inventory_slots[i]->update(inventory.slot(i));
	}
}

std::optional<ChestSlot> ChestView::slot_at(int x, int y) const
{
	if (!shown) {
		return std::nullopt;
	}
	SDL2pp::Rect panel = panel_rect();
	SDL2pp::Point point(x, y);
	for (std::size_t i = 0; i < chest_slots.size(); ++i) {
		if (chest_slot_rect(panel, i).Contains(point)) {
			return ChestSlot{ ChestSide::CHEST, i };
		}
	}
	for (std::size_t i = 0; i < inventory_slots.size(); ++i) {
		if (inventory_slot_rect(panel, i).Contains(point)) {
			return ChestSlot{ ChestSide::INVENTORY, i };
		}
	}
	return std::nullopt;
}

void ChestView::draw()
{
	if (!shown) {
		return;
	}
	SDL2pp::Rect panel = panel_rect();
	hud.panel().draw(canvas, panel);
	title.draw(panel.x + (panel.w - title.width()) / 2,
		   panel.y + PADDING_PX);
	for (std::size_t i = 0; i < chest_slots.size(); ++i) {
		chest_slots[i]->draw(chest_slot_rect(panel, i));
	}
	for (std::size_t i = 0; i < inventory_slots.size(); ++i) {
		inventory_slots[i]->draw(inventory_slot_rect(panel, i));
	}
}
