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
#include "client/src/view/constants/sprite_sizes.h"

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
	const std::map<common::Direction, int> DIRECTION_TO_ROW;

	int head_drop(SheetCell cell) const;
	SDL2pp::Color hair_color(const Appearance &look) const;

	// Worn under the arms: pants and shirt.
	void add_clothes_under_arms(SheetCell cell, common::Direction dir,
				    const Appearance &look,
				    std::vector<FarmerLayer> &layers) const;
	// Worn over the arms: hair, accessory and hat.
	void add_clothes_over_arms(SheetCell cell, common::Direction dir,
				   const Appearance &look,
				   std::vector<FarmerLayer> &layers) const;

	FarmerCatalog(const FarmerCatalog &) = delete;
	FarmerCatalog &operator=(const FarmerCatalog &) = delete;

    public:
	FarmerCatalog(SpriteFactory &factory, const ClothesCatalog &clothes);

	int row_of(common::Direction dir) const;

	Sprite body_at(SheetCell cell) const;
	Sprite arms_at(SheetCell cell) const;

	Sprite body(int column, common::Direction dir) const;
	Sprite arms(int column, common::Direction dir) const;

	// Every layer of the farmer in pose `cell`, looking at `dir`.
	std::vector<FarmerLayer>
	layers(SheetCell cell, common::Direction dir,
	       const std::optional<Appearance> &look) const;

	Sprite held_tool(const std::string &sheet, const SheetRect &rect) const;

	~FarmerCatalog() = default;
};

#endif // __FARMER_CATALOG_H__
