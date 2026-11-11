#ifndef __HOTBAR_VIEW_H__
#define __HOTBAR_VIEW_H__

#include <cstddef>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/inventory.h"
#include "client/src/view/catalogs/item_catalog.h"

// Draws the inventory bar at the bottom of the screen, in screen coordinates.
class HotbarView {
    private:
	SDL2pp::Renderer &renderer;
	const ItemCatalog &catalog;
	int screen_width;
	int screen_height;

	SDL2pp::Rect bar_rect() const;
	SDL2pp::Rect slot_rect(std::size_t index) const;

	void draw_background();
	void draw_slot(const InventorySlot &slot, std::size_t index,
		       bool selected);
	void draw_slot_fill(const SDL2pp::Rect &cell);
	void draw_icon(const std::string &item_id, const SDL2pp::Rect &cell);
	void draw_selection(const SDL2pp::Rect &cell);

    public:
	HotbarView(SDL2pp::Renderer &sdl_renderer, const ItemCatalog &catalog,
		   int screen_w, int screen_h);

	void set_screen_size(int screen_w, int screen_h);
	void draw(const Inventory &inventory);
};

#endif // __HOTBAR_VIEW_H__
