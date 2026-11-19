#ifndef __CLOTHES_CATALOG_H__
#define __CLOTHES_CATALOG_H__

#include <string>

#include "client/src/customization/clothes_sheets.h"
#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/view_constants.h"
#include "common/customization/appearance.h"
#include "common/direction.h"

// Sprite catalog for the clothes of the farmer. Facing left uses the right
// frame: the view mirrors it, like the body.
class ClothesCatalog {
    private:
	using SheetCell = SpriteSizes::SheetCell;
	using Sheet = ClothesSheets::Sheet;

	SpriteFactory &factory;

	// Frame `row` (0 is the front) of sheet option `pick`.
	Sprite frame(const std::string &sheet, const Sheet &layout, int pick,
		     int row) const;

	ClothesCatalog(const ClothesCatalog &) = delete;
	ClothesCatalog &operator=(const ClothesCatalog &) = delete;

    public:
	explicit ClothesCatalog(SpriteFactory &factory);

	Sprite hair(Customization::Hair hair, Direction dir) const;
	Sprite shirt(Customization::Shirt shirt, Direction dir) const;
	// Pants follow the body: same cell of the farmer sheet.
	Sprite pants(Customization::Pants pants, SheetCell cell) const;

	// NONE means nothing is worn. Accessories aren't seen from behind.
	bool has_hat(Customization::Hat hat) const;
	Sprite hat(Customization::Hat hat, Direction dir) const;
	bool has_accessory(Customization::Accessory accessory,
			   Direction dir) const;
	Sprite accessory(Customization::Accessory accessory,
			 Direction dir) const;
	// Grey accessories (beards) are drawn with the hair color.
	bool takes_hair_color(Customization::Accessory accessory) const;

	~ClothesCatalog() = default;
};

#endif // __CLOTHES_CATALOG_H__
