#include "hotbar_view.h"

#include <string>
#include <unordered_map>

#include "../sprite_layout.h"

static const int SLOT_PX = TILE_PX * SCALE; // 48
static const int SLOT_SHADOW_PX = 2;
static const int GAP_PX = 6;
static const int BOTTOM_MARGIN_PX = 10;
static const int SELECTED_BORDER_PX = 3;

static const SDL2pp::Color FRAME(121, 72, 38);
static const SDL2pp::Color FRAME_EDGE(82, 46, 22);
static const SDL2pp::Color SLOT(240, 206, 150);
static const SDL2pp::Color SLOT_SHADOW(206, 162, 104);
static const SDL2pp::Color SELECTED(220, 40, 40);

// Where the icon of an item is: which sheet and which part of it.
struct ItemIcon {
	std::string sheet;
	SDL2pp::Rect src;
};

static const std::unordered_map<std::string, ItemIcon> ITEM_ICONS = {
	{ "shovel", { TOOLS_SHEET, SDL2pp::Rect(80, 32, TILE_PX, TILE_PX) } },
	{ "watering_can",
	  { TOOLS_SHEET, SDL2pp::Rect(32, 224, TILE_PX, TILE_PX) } },
	{ "pickaxe", { TOOLS_SHEET, SDL2pp::Rect(80, 96, TILE_PX, TILE_PX) } },
	{ "sword", { WEAPONS_SHEET, SDL2pp::Rect(0, 0, TILE_PX, TILE_PX) } },
};

HotbarView::HotbarView(SDL2pp::Renderer &sdl_renderer,
		       TextureManager &texture_manager, int screen_w,
		       int screen_h)
	: renderer(sdl_renderer)
	, textures(texture_manager)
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
	renderer.SetDrawColor(FRAME);
	renderer.FillRect(bar);
	renderer.SetDrawColor(FRAME_EDGE);
	renderer.DrawRect(bar);
}

void HotbarView::draw_slot(const InventorySlot &slot, std::size_t index,
			   bool selected)
{
	SDL2pp::Rect cell = slot_rect(index);

	renderer.SetDrawColor(SLOT_SHADOW);
	renderer.FillRect(cell);
	renderer.SetDrawColor(SLOT);
	renderer.FillRect(SDL2pp::Rect(cell.x + SLOT_SHADOW_PX,
				       cell.y + SLOT_SHADOW_PX,
				       cell.w - SLOT_SHADOW_PX, cell.h - 2));

	if (!slot.empty())
		draw_icon(slot, cell);

	if (selected) {
		renderer.SetDrawColor(SELECTED);
		for (int b = 0; b < SELECTED_BORDER_PX; ++b)
			renderer.DrawRect(
				SDL2pp::Rect(cell.x - b, cell.y - b,
					     cell.w + SLOT_SHADOW_PX * b,
					     cell.h + SLOT_SHADOW_PX * b));
	}
}

void HotbarView::draw_icon(const InventorySlot &slot, const SDL2pp::Rect &cell)
{
	auto icon = ITEM_ICONS.find(slot.item_id);
	if (icon == ITEM_ICONS.end())
		return;

	const ItemIcon &found = icon->second;
	renderer.Copy(textures.get(found.sheet), found.src, cell);
}
