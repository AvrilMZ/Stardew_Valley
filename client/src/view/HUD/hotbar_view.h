#ifndef __HOTBAR_VIEW_H__
#define __HOTBAR_VIEW_H__

#include <cstddef>
#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "../../model/inventory.h"
#include "../SDL/sprite.h"
#include "../SDL/sprite_factory.h"

// Draws the inventory bar at the bottom of the screen.
// Uses screen coordinates
class HotbarView {
    private:
	SDL2pp::Renderer &renderer;
	std::unordered_map<std::string, Sprite> item_icons; // by item id
	int screen_width;
	int screen_height;

	SDL2pp::Rect bar_rect() const;
	SDL2pp::Rect slot_rect(std::size_t index) const;

	void draw_background();
	void draw_slot(const InventorySlot &slot, std::size_t index,
		       bool selected);
	void draw_icon(const InventorySlot &slot, const SDL2pp::Rect &cell);

    public:
	HotbarView(SDL2pp::Renderer &sdl_renderer, SpriteFactory &sprites,
		   int screen_w, int screen_h);

	void set_screen_size(int screen_w, int screen_h);
	void draw(const Inventory &inventory);
};

#endif // __HOTBAR_VIEW_H__
