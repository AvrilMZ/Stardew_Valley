#include "hotbar_view.h"

#include "hud_style.h"
#include "client/src/view/sprite_layout.h"

namespace Hotbar
{
inline constexpr int SLOT_SHADOW_PX = 2;
inline constexpr int GAP_PX = 6;
inline constexpr int BOTTOM_MARGIN_PX = 10;
inline constexpr int SELECTED_BORDER_PX = 3;
} // namespace Hotbar

using Hotbar::BOTTOM_MARGIN_PX;
using Hotbar::GAP_PX;
using Hotbar::SELECTED_BORDER_PX;
using Hotbar::SLOT_SHADOW_PX;

HotbarView::HotbarView(SDL2pp::Renderer &sdl_renderer,
		       const ItemCatalog &catalog, int screen_w, int screen_h)
	: renderer(sdl_renderer)
	, catalog(catalog)
	, screen_width(screen_w)
	, screen_height(screen_h)
{
}

void HotbarView::set_screen_size(int screen_w, int screen_h)
{
	screen_width = screen_w;
	screen_height = screen_h;
}

void HotbarView::draw(const Inventory &inventory)
{
	draw_background();
	for (std::size_t i = 0; i < inventory.size(); ++i)
		draw_slot(inventory.slot(i), i, i == inventory.get_selected());
}

SDL2pp::Rect HotbarView::bar_rect() const
{
	int slots = static_cast<int>(INVENTORY_SLOTS);
	int w = slots * Tiles::PX_PER_TILE + (slots + 1) * GAP_PX;
	int h = Tiles::PX_PER_TILE + 2 * GAP_PX;
	return SDL2pp::Rect((screen_width - w) / 2,
			    screen_height - h - BOTTOM_MARGIN_PX, w, h);
}

SDL2pp::Rect HotbarView::slot_rect(std::size_t index) const
{
	SDL2pp::Rect bar = bar_rect();
	int i = static_cast<int>(index);
	return SDL2pp::Rect(bar.x + GAP_PX + i * (Tiles::PX_PER_TILE + GAP_PX),
			    bar.y + GAP_PX, Tiles::PX_PER_TILE,
			    Tiles::PX_PER_TILE);
}

void HotbarView::draw_background()
{
	SDL2pp::Rect bar = bar_rect();
	renderer.SetDrawColor(HUD_FRAME);
	renderer.FillRect(bar);
	renderer.SetDrawColor(HUD_FRAME_EDGE);
	renderer.DrawRect(bar);
}

void HotbarView::draw_slot(const InventorySlot &slot, std::size_t index,
			   bool selected)
{
	SDL2pp::Rect cell = slot_rect(index);

	draw_slot_fill(cell);
	if (!slot.empty())
		draw_icon(slot.item_id, cell);
	if (selected)
		draw_selection(cell);
}

void HotbarView::draw_slot_fill(const SDL2pp::Rect &cell)
{
	renderer.SetDrawColor(HUD_FILL_SHADOW);
	renderer.FillRect(cell);
	renderer.SetDrawColor(HUD_FILL);
	renderer.FillRect(
		SDL2pp::Rect(cell.x + SLOT_SHADOW_PX, cell.y + SLOT_SHADOW_PX,
			     cell.w - SLOT_SHADOW_PX, cell.h - SLOT_SHADOW_PX));
}

void HotbarView::draw_icon(const std::string &item_id, const SDL2pp::Rect &cell)
{
	if (!catalog.has_icon(item_id))
		return;

	Sprite icon = catalog.icon(item_id);
	renderer.Copy(icon.texture.get(), icon.src, cell);
}

// Border around the selected slot, growing outwards.
void HotbarView::draw_selection(const SDL2pp::Rect &cell)
{
	renderer.SetDrawColor(HUD_SELECTED);
	for (int b = 0; b < SELECTED_BORDER_PX; ++b)
		renderer.DrawRect(SDL2pp::Rect(cell.x - b, cell.y - b,
					       cell.w + 2 * b, cell.h + 2 * b));
}
