#ifndef __CHEST_VIEW_H__
#define __CHEST_VIEW_H__

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/chest_state.h"
#include "client/src/model/world_state.h"
#include "client/src/view/HUD/widgets/slot_view.h"
#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"

// Open chest: a panel with the chest's slots in a grid and the player's
// inventory in a row below.
class ChestView {
    private:
	Canvas &canvas;
	SDL2pp::Font &quantity_font;
	const ItemCatalog &catalog;
	const HudCatalog &hud;
	TextLabel title;
	// One per slot: each has its own quantity text.
	std::vector<std::unique_ptr<SlotView> > chest_slots;
	std::vector<std::unique_ptr<SlotView> > inventory_slots;
	bool shown;
	SDL2pp::Point screen;

	// Creates slots until there is one per slot of the chest.
	void grow_chest_slots(std::size_t size);
	int chest_rows() const;
	SDL2pp::Rect panel_rect() const;
	int chest_top(const SDL2pp::Rect &panel) const;
	SDL2pp::Rect chest_slot_rect(const SDL2pp::Rect &panel,
				     std::size_t index) const;
	// Centered below the chest.
	SDL2pp::Rect inventory_slot_rect(const SDL2pp::Rect &panel,
					 std::size_t index) const;

	ChestView(const ChestView &) = delete;
	ChestView &operator=(const ChestView &) = delete;

    public:
	ChestView(Canvas &canvas, SDL2pp::Font &title_font,
		  SDL2pp::Font &quantity_font, const ItemCatalog &catalog,
		  const HudCatalog &hud);

	void update(const WorldState &state, const SDL2pp::Point &screen_size);
	std::optional<ChestSlot> slot_at(int x, int y) const;
	void draw();

	~ChestView() = default;
};

#endif // __CHEST_VIEW_H__
