#ifndef __HUD_CATALOG_H__
#define __HUD_CATALOG_H__

#include <string>

#include "client/src/view/HUD/widgets/nine_slice.h"
#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "common/map/point_of_interest_kind.h"
#include "common/quality.h"

// Sprite catalog for the HUD: panels, inventory slots, the clock with the
// gold box, and the health and energy bars.
class HudCatalog {
    private:
	SpriteFactory &factory;

	Sprite cut(const std::string &sheet,
		   const SpriteSizes::SheetRect &rect) const;

	HudCatalog(const HudCatalog &) = delete;
	HudCatalog &operator=(const HudCatalog &) = delete;

    public:
	explicit HudCatalog(SpriteFactory &factory);

	NineSlice panel() const;
	// The same panel with a thinner border, for small buttons.
	NineSlice small_panel() const;
	Sprite slot() const;
	NineSlice selected_slot() const;
	bool has_quality_star(Quality quality) const;
	Sprite quality_star(Quality quality) const;

	Sprite clock() const;
	Sprite clock_hand() const;
	Sprite money_box() const;
	// Digit (0 to 9) of the gold box. White: tint it before drawing.
	Sprite money_digit(int digit) const;

	Sprite health_bar() const;
	Sprite energy_bar() const;

	Sprite ok_button() const;
	Sprite cancel_button() const;
	Sprite copy_button() const;

	Sprite coin(int frame) const;
	Sprite check() const;
	// Only valid for SpriteSizes::WorldMap::POINT_ICONS.
	Sprite point_icon(PointOfInterestKind kind) const;

	NineSlice chat_history_box() const;
	NineSlice chat_input_box() const;

	~HudCatalog() = default;
};

#endif // __HUD_CATALOG_H__
