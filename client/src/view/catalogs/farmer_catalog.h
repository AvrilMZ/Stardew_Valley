#ifndef __FARMER_CATALOG_H__
#define __FARMER_CATALOG_H__

#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/customization/appearance.h"
#include "common/direction.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "client/src/view/catalogs/clothes_catalog.h"
#include "client/src/view/view_constants.h"

// One sprite of the farmer: body, arms or a piece of clothing.
struct FarmerLayer {
	Sprite sprite;
	// Top-left, in sheet px, from the top-left of the body.
	SpriteSizes::SheetPoint offset;
	// Multiplies the sprite's colors (grey hair and beards).
	std::optional<SDL2pp::Color> tint;
};

// Sprite catalog for the farmer and the tool in its hand. Knows how the
// farmer looks: which layers it's made of and where each one goes.
class FarmerCatalog {
    private:
	using SheetCell = SpriteSizes::SheetCell;
	using SheetRect = SpriteSizes::SheetRect;
	using Appearance = Customization::Appearance;

	SpriteFactory &factory;
	const ClothesCatalog &clothes;
	const std::map<Direction, int> DIRECTION_TO_ROW;

	static int head_drop(SheetCell cell);
	static SDL2pp::Color hair_color(const Appearance &look);

	// Worn under the arms: pants and shirt.
	void add_clothes_under_arms(SheetCell cell, Direction dir,
				    const Appearance &look,
				    std::vector<FarmerLayer> &layers) const;
	// Worn over the arms: hair, accessory and hat.
	void add_clothes_over_arms(SheetCell cell, Direction dir,
				   const Appearance &look,
				   std::vector<FarmerLayer> &layers) const;

	FarmerCatalog(const FarmerCatalog &) = delete;
	FarmerCatalog &operator=(const FarmerCatalog &) = delete;

    public:
	FarmerCatalog(SpriteFactory &factory, const ClothesCatalog &clothes);

	int row_of(Direction dir) const;

	Sprite body_at(SheetCell cell) const;
	Sprite arms_at(SheetCell cell) const;

	Sprite body(int column, Direction dir) const;
	Sprite arms(int column, Direction dir) const;

	// Every layer of the farmer in pose `cell`, looking at `dir`, from back
	// to front. Without a look (character not received yet), just the body.
	std::vector<FarmerLayer>
	layers(SheetCell cell, Direction dir,
	       const std::optional<Appearance> &look) const;

	Sprite held_tool(const std::string &sheet, const SheetRect &rect) const;

	~FarmerCatalog() = default;
};

#endif // __FARMER_CATALOG_H__
