#include "hotbar_view.h"

#include "hud_style.h"
#include "../sprite_layout.h"
#include "../sprite_sizes.h"

using SpriteSizes::SheetCell;
namespace ItemIcons = SpriteSizes::ItemIcons;

constexpr int SLOT_PX = Tiles::PX_PER_TILE; // 48
constexpr int SLOT_SHADOW_PX = 2;
constexpr int GAP_PX = 6;
constexpr int BOTTOM_MARGIN_PX = 10;
constexpr int SELECTED_BORDER_PX = 3;

namespace
{
Sprite icon(SpriteFactory &sprites, const std::string &sheet, SheetCell cell)
{
	return sprites.tile(sheet, cell.col, cell.row);
}
} // namespace

// Draws the player's inventory.
HotbarView::HotbarView(SDL2pp::Renderer &sdl_renderer, SpriteFactory &sprites,
		       int screen_w, int screen_h)
	: renderer(sdl_renderer)
	, item_icons{
		{ "shovel", icon(sprites, Sheets::TOOLS, ItemIcons::SHOVEL) },
		{ "watering_can",
		  icon(sprites, Sheets::TOOLS, ItemIcons::WATERING_CAN) },
		{ "pickaxe", icon(sprites, Sheets::TOOLS, ItemIcons::PICKAXE) },
		{ "sword", icon(sprites, Sheets::WEAPONS, ItemIcons::SWORD) },
	}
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

// Bar
SDL2pp::Rect HotbarView::bar_rect() const
{
	int slots = static_cast<int>(INVENTORY_SLOTS);
	int w = slots * SLOT_PX + (slots + 1) * GAP_PX;
	int h = SLOT_PX + 2 * GAP_PX;
	return SDL2pp::Rect((screen_width - w) / 2,
			    screen_height - h - BOTTOM_MARGIN_PX, w, h);
}

SDL2pp::Rect HotbarView::slot_rect(std::size_t index) const
{
	SDL2pp::Rect bar = bar_rect();
	int i = static_cast<int>(index);
	return SDL2pp::Rect(bar.x + GAP_PX + i * (SLOT_PX + GAP_PX),
			    bar.y + GAP_PX, SLOT_PX, SLOT_PX);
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

	renderer.SetDrawColor(HUD_FILL_SHADOW);
	renderer.FillRect(cell);
	renderer.SetDrawColor(HUD_FILL);
	renderer.FillRect(
		SDL2pp::Rect(cell.x + SLOT_SHADOW_PX, cell.y + SLOT_SHADOW_PX,
			     cell.w - SLOT_SHADOW_PX, cell.h - SLOT_SHADOW_PX));

	if (!slot.empty())
		draw_icon(slot, cell);

	if (selected) {
		renderer.SetDrawColor(HUD_SELECTED);
		for (int b = 0; b < SELECTED_BORDER_PX; ++b)
			renderer.DrawRect(SDL2pp::Rect(cell.x - b, cell.y - b,
						       cell.w + 2 * b,
						       cell.h + 2 * b));
	}
}

void HotbarView::draw_icon(const InventorySlot &slot, const SDL2pp::Rect &cell)
{
	auto icon = item_icons.find(slot.item_id);
	if (icon == item_icons.end())
		return;

	const Sprite &sprite = icon->second;
	renderer.Copy(sprite.texture.get(), sprite.src, cell);
}
