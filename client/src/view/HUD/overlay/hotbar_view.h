#ifndef __HOTBAR_VIEW_H__
#define __HOTBAR_VIEW_H__

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/world_state.h"
#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/model/inventory.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"

// Draws the inventory bar, in screen coordinates.
class HotbarView {
    private:
	Canvas &canvas;
	const ItemCatalog &catalog;
	const HudCatalog &hud;
	SDL2pp::Font &font;
	std::vector<std::unique_ptr<TextLabel> > quantities;
	Inventory inventory;
	int screen_width;
	int screen_height;
	bool on_top = false;

	int bar_height() const;
	SDL2pp::Rect bar_rect() const;
	SDL2pp::Rect slot_rect(std::size_t index) const;
	// Fits the icon in the cell keeping its proportions, so a tall one
	// (like a lamp) is not squashed.
	SDL2pp::Rect icon_rect(const SDL2pp::Rect &cell,
			       const Sprite &icon) const;
	SDL2pp::Rect selection_rect(const SDL2pp::Rect &cell) const;

	void update_quantities();

	void draw_icon(const std::string &item_id, const SDL2pp::Rect &cell);
	void draw_quality(const InventorySlot &slot, const SDL2pp::Rect &cell);
	void draw_quantity(const InventorySlot &slot, std::size_t index,
			   const SDL2pp::Rect &cell);
	void draw_item(const InventorySlot &slot, std::size_t index,
		       const SDL2pp::Rect &cell);
	void draw_selection(const SDL2pp::Rect &cell);
	void draw_slot(const InventorySlot &slot, std::size_t index,
		       bool selected);

	HotbarView(const HotbarView &) = delete;
	HotbarView &operator=(const HotbarView &) = delete;

    public:
	HotbarView(Canvas &canvas, SDL2pp::Font &font,
		   const ItemCatalog &catalog, const HudCatalog &hud);

	void set_on_top(bool top);
	int bottom_y() const;

	void update(const WorldState &state, const SDL2pp::Point &screen);
	void draw();

	~HotbarView() = default;
};

#endif // __HOTBAR_VIEW_H__
