#ifndef __SLOT_VIEW_H__
#define __SLOT_VIEW_H__

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/inventory.h"
#include "client/src/view/HUD/widgets/text_label.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/item_catalog.h"

// An inventory slot: its background and the item in it, with its quality
// star and how many there are.
class SlotView {
    private:
	Canvas &canvas;
	const ItemCatalog &catalog;
	const HudCatalog &hud;
	TextLabel quantity;
	InventorySlot slot;

	// Fits the icon in the cell keeping its proportions, so a tall one
	// (like a lamp) is not squashed, and a small one is not stretched.
	SDL2pp::Rect icon_rect(const SDL2pp::Rect &cell,
			       const Sprite &icon) const;
	void draw_icon(const SDL2pp::Rect &cell);
	void draw_quality(const SDL2pp::Rect &cell);
	void draw_quantity(const SDL2pp::Rect &cell);

	SlotView(const SlotView &) = delete;
	SlotView &operator=(const SlotView &) = delete;

    public:
	SlotView(Canvas &canvas, SDL2pp::Font &font, const ItemCatalog &catalog,
		 const HudCatalog &hud);

	void update(const InventorySlot &new_slot);
	void draw(const SDL2pp::Rect &cell);

	~SlotView() = default;
};

#endif // __SLOT_VIEW_H__
