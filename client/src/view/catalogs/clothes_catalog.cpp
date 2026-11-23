#include "clothes_catalog.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>

namespace Clothes = ClothesSheets;

namespace
{
// Row of the frame for each direction.
const std::map<common::Direction, int> HAIR_ROWS = {
	{ common::Direction::DOWN, 0 },
	{ common::Direction::RIGHT, 1 },
	{ common::Direction::LEFT, 1 },
	{ common::Direction::UP, 2 }
};
// Shirts and hats: front, right, left, back.
const std::map<common::Direction, int> FOUR_SIDED_ROWS = {
	{ common::Direction::DOWN, 0 },
	{ common::Direction::RIGHT, 1 },
	{ common::Direction::LEFT, 1 },
	{ common::Direction::UP, 3 }
};
// Accessories
const std::map<common::Direction, int> ACCESSORY_ROWS = {
	{ common::Direction::DOWN, 0 },
	{ common::Direction::RIGHT, 1 },
	{ common::Direction::LEFT, 1 }
};

// Sheet option of enum value `option`. With a NONE value, it is skipped.
// Unknown values fall back to the first option.
template <typename Option, std::size_t N>
int pick_of(Option option, const std::array<int, N> &picks, bool has_none)
{
	std::size_t index = static_cast<std::size_t>(option);
	if (has_none)
		index -= 1;
	if (index >= picks.size())
		index = 0;
	return picks[index];
}
} // namespace

ClothesCatalog::ClothesCatalog(SpriteFactory &factory)
	: factory(factory)
{
}

Sprite ClothesCatalog::frame(const std::string &sheet, const Sheet &layout,
			     int pick, int row) const
{
	SDL2pp::Rect src((pick % layout.columns) * layout.step_x,
			 (pick / layout.columns) * layout.step_y +
				 row * layout.h,
			 layout.w, layout.h);
	return factory.from_rect(sheet, src);
}

Sprite ClothesCatalog::hair(Customization::Hair hair,
			    common::Direction dir) const
{
	return frame(Sheets::HAIRSTYLES, Clothes::HAIR,
		     pick_of(hair, Clothes::HAIR_PICKS, false),
		     HAIR_ROWS.at(dir));
}

Sprite ClothesCatalog::shirt(Customization::Shirt shirt,
			     common::Direction dir) const
{
	return frame(Sheets::SHIRTS, Clothes::SHIRT,
		     pick_of(shirt, Clothes::SHIRT_PICKS, false),
		     FOUR_SIDED_ROWS.at(dir));
}

Sprite ClothesCatalog::pants(Customization::Pants pants, SheetCell cell) const
{
	const Sheet &layout = Clothes::PANTS;
	int pick = pick_of(pants, Clothes::PANTS_PICKS, false);
	SDL2pp::Rect src(
		(pick % layout.columns) * layout.step_x + cell.col * layout.w,
		(pick / layout.columns) * layout.step_y + cell.row * layout.h,
		layout.w, layout.h);
	return factory.from_rect(Sheets::PANTS, src);
}

bool ClothesCatalog::has_hat(Customization::Hat hat) const
{
	return hat != Customization::Hat::NONE;
}

Sprite ClothesCatalog::hat(Customization::Hat hat, common::Direction dir) const
{
	return frame(Sheets::HATS, Clothes::HAT,
		     pick_of(hat, Clothes::HAT_PICKS, true),
		     FOUR_SIDED_ROWS.at(dir));
}

bool ClothesCatalog::has_accessory(Customization::Accessory accessory,
				   common::Direction dir) const
{
	return accessory != Customization::Accessory::NONE &&
	       ACCESSORY_ROWS.find(dir) != ACCESSORY_ROWS.end();
}

Sprite ClothesCatalog::accessory(Customization::Accessory accessory,
				 common::Direction dir) const
{
	return frame(Sheets::ACCESSORIES, Clothes::ACCESSORY,
		     pick_of(accessory, Clothes::ACCESSORY_PICKS, true),
		     ACCESSORY_ROWS.at(dir));
}

bool ClothesCatalog::takes_hair_color(Customization::Accessory accessory) const
{
	const auto &tinted = Clothes::HAIR_TINTED_ACCESSORIES;
	int pick = pick_of(accessory, Clothes::ACCESSORY_PICKS, true);
	return std::find(tinted.begin(), tinted.end(), pick) != tinted.end();
}
