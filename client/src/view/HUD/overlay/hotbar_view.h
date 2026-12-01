#ifndef __HOTBAR_VIEW_H__
#define __HOTBAR_VIEW_H__

#include <cstddef>
#include <memory>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/world_state.h"
#include "client/src/view/HUD/widgets/slot_view.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"

// Draws the inventory bar, in screen coordinates.
class HotbarView {
    private:
	Canvas &canvas;
	const HudCatalog &hud;
	// One per inventory slot: each has its own quantity text.
	std::vector<std::unique_ptr<SlotView> > slots;
	std::size_t selected;
	int screen_width;
	int screen_height;
	bool on_top;
	// While a chest is open: its panel already shows the inventory.
	bool hidden;

	int bar_height() const;
	SDL2pp::Rect bar_rect() const;
	SDL2pp::Rect slot_rect(std::size_t index) const;
	SDL2pp::Rect selection_rect(const SDL2pp::Rect &cell) const;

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
