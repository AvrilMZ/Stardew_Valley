#ifndef __FARMER_CATALOG_H__
#define __FARMER_CATALOG_H__

#include <map>
#include <string>

#include "common/direction.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/view_constants.h"

// Sprite catalog for the farmer and the tool in its hand.
class FarmerCatalog {
    private:
	using SheetCell = SpriteSizes::SheetCell;
	using SheetRect = SpriteSizes::SheetRect;

	SpriteFactory &factory;
	const std::map<Direction, int> DIRECTION_TO_ROW;

	FarmerCatalog(const FarmerCatalog &) = delete;
	FarmerCatalog &operator=(const FarmerCatalog &) = delete;

    public:
	explicit FarmerCatalog(SpriteFactory &factory);

	int row_of(Direction dir) const;

	Sprite body_at(SheetCell cell) const;
	Sprite arms_at(SheetCell cell) const;

	Sprite body(int column, Direction dir) const;
	Sprite arms(int column, Direction dir) const;

	Sprite held_tool(const std::string &sheet, const SheetRect &rect) const;

	~FarmerCatalog() = default;
};

#endif // __FARMER_CATALOG_H__
