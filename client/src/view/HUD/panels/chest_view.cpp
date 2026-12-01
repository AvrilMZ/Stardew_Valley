#include "chest_view.h"

#include "client/src/view/constants/layout.h"

using Layout::Chest::COLUMNS;
using Layout::Chest::GAP_PX;
using Layout::Chest::OK_PX;
using Layout::Chest::PADDING_PX;
using Layout::Chest::SLOT_PX;
using Side = Protocol::Client::Message::ContainerMoveItem::Side;

ChestView::ChestView(Canvas &canvas, SDL2pp::Font &quantity_font,
		     const ItemCatalog &catalog, const HudCatalog &hud)
	: canvas(canvas)
	, quantity_font(quantity_font)
	, catalog(catalog)
	, hud(hud)
	, shown(false)
	, screen(0, 0)
{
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

// The chest's rows and the inventory row, with a gap between them.
SDL2pp::Rect ChestView::panel_rect() const
{
	int w = COLUMNS * SLOT_PX + 2 * PADDING_PX;
	int h = chest_rows() * SLOT_PX + GAP_PX + SLOT_PX + 2 * PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

int ChestView::chest_top(const SDL2pp::Rect &panel) const
{
	return panel.y + PADDING_PX;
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
	int x = panel.x + PADDING_PX + static_cast<int>(index) * SLOT_PX;
	int y = chest_top(panel) + chest_rows() * SLOT_PX + GAP_PX;
	return SDL2pp::Rect(x, y, SLOT_PX, SLOT_PX);
}

SDL2pp::Rect ChestView::ok_rect(const SDL2pp::Rect &panel) const
{
	SDL2pp::Rect row = inventory_slot_rect(panel, 0);
	int x = panel.x + panel.w - PADDING_PX - OK_PX;
	int y = row.y + (SLOT_PX - OK_PX) / 2;
	return SDL2pp::Rect(x, y, OK_PX, OK_PX);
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
			return ChestSlot{ Side::CONTAINER, i };
		}
	}
	for (std::size_t i = 0; i < inventory_slots.size(); ++i) {
		if (inventory_slot_rect(panel, i).Contains(point)) {
			return ChestSlot{ Side::INVENTORY, i };
		}
	}
	return std::nullopt;
}

bool ChestView::ok_at(int x, int y) const
{
	return shown && ok_rect(panel_rect()).Contains(SDL2pp::Point(x, y));
}

void ChestView::draw()
{
	if (!shown) {
		return;
	}
	SDL2pp::Rect panel = panel_rect();
	hud.panel().draw(canvas, panel);
	for (std::size_t i = 0; i < chest_slots.size(); ++i) {
		chest_slots[i]->draw(chest_slot_rect(panel, i));
	}
	for (std::size_t i = 0; i < inventory_slots.size(); ++i) {
		inventory_slots[i]->draw(inventory_slot_rect(panel, i));
	}
	canvas.draw(Drawable(hud.ok_button(), ok_rect(panel)));
}
