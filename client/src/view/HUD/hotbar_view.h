#ifndef __HOTBAR_VIEW_H__
#define __HOTBAR_VIEW_H__

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "text_label.h"
#include "client/src/model/inventory.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"

// Draws the inventory bar, in screen coordinates.
// If it covers the player, it is drawn on top.
class HotbarView {
    private:
	SDL2pp::Renderer &renderer;
	const ItemCatalog &catalog;
	const HudCatalog &hud;
	SDL2pp::Font font;
	std::vector<std::unique_ptr<TextLabel> > quantities;
	int screen_width;
	int screen_height;
	bool on_top = false;

	int bar_height() const;
	SDL2pp::Rect bar_rect() const;
	SDL2pp::Rect slot_rect(std::size_t index) const;
	SDL2pp::Rect icon_rect(const SDL2pp::Rect &cell) const;
	SDL2pp::Rect selection_rect(const SDL2pp::Rect &cell) const;

	void draw_slot(const InventorySlot &slot, std::size_t index,
		       bool selected);
	void draw_icon(const std::string &item_id, const SDL2pp::Rect &cell);
	void draw_quantity(const InventorySlot &slot, std::size_t index,
			   const SDL2pp::Rect &cell);
	void draw_quality(const InventorySlot &slot, const SDL2pp::Rect &cell);

	HotbarView(const HotbarView &) = delete;
	HotbarView &operator=(const HotbarView &) = delete;

    public:
	HotbarView(SDL2pp::Renderer &sdl_renderer, const ItemCatalog &catalog,
		   const HudCatalog &hud, int screen_w, int screen_h);

	void set_screen_size(int screen_w, int screen_h);
	void set_on_top(bool top);
	// Top edge of the bar when it is at the bottom, wherever it is now.
	// Used to decide where to put it without flickering.
	int bottom_y() const;

	void draw(const Inventory &inventory);

	~HotbarView() = default;
};

#endif // __HOTBAR_VIEW_H__
