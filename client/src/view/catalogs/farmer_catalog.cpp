#include "farmer_catalog.h"
#include "client/src/customization/clothes_sheets.h"
#include "client/src/view/sprite_layout.h"

namespace Farmer = SpriteSizes::Farmer;
namespace Offset = ClothesSheets::Offset;

FarmerCatalog::FarmerCatalog(SpriteFactory &factory,
			     const ClothesCatalog &clothes)
	: factory(factory)
	, clothes(clothes)
	, DIRECTION_TO_ROW({
		  { common::Direction::DOWN, 0 },
		  { common::Direction::RIGHT, 1 },
		  { common::Direction::LEFT, 1 },
		  { common::Direction::UP, 2 },
	  })
{
}

int FarmerCatalog::row_of(common::Direction dir) const
{
	return DIRECTION_TO_ROW.at(dir);
}

Sprite FarmerCatalog::body_at(SheetCell cell) const
{
	SDL2pp::Rect src(cell.col * Farmer::FRAME_W, cell.row * Farmer::FRAME_H,
			 Farmer::FRAME_W, Farmer::FRAME_H);
	return factory.from_rect(Sheets::FARMER, src);
}

Sprite FarmerCatalog::arms_at(SheetCell cell) const
{
	Sprite sprite = body_at(cell);
	sprite.src.x += Farmer::ARMS_OFFSET_PX;
	return sprite;
}

Sprite FarmerCatalog::body(int column, common::Direction dir) const
{
	return body_at({ column, row_of(dir) });
}

Sprite FarmerCatalog::arms(int column, common::Direction dir) const
{
	return arms_at({ column, row_of(dir) });
}

int FarmerCatalog::head_drop(SheetCell cell) const
{
	auto found = Farmer::HEAD_DROP.find({ cell.col, cell.row });
	if (found == Farmer::HEAD_DROP.end())
		return 0;
	return found->second;
}

SDL2pp::Color FarmerCatalog::hair_color(const Appearance &look) const
{
	const Customization::Color &color = look.hair_color;
	return SDL2pp::Color(color.r, color.g, color.b);
}

std::vector<FarmerLayer>
FarmerCatalog::layers(SheetCell cell, common::Direction dir,
		      const std::optional<Appearance> &look) const
{
	std::vector<FarmerLayer> layers;
	layers.push_back({ body_at(cell), { 0, 0 }, std::nullopt });
	if (look.has_value())
		add_clothes_under_arms(cell, dir, look.value(), layers);
	layers.push_back({ arms_at(cell), { 0, 0 }, std::nullopt });
	if (look.has_value())
		add_clothes_over_arms(cell, dir, look.value(), layers);
	return layers;
}

void FarmerCatalog::add_clothes_under_arms(
	SheetCell cell, common::Direction dir, const Appearance &look,
	std::vector<FarmerLayer> &layers) const
{
	int drop = head_drop(cell);
	layers.push_back(
		{ clothes.pants(look.pants, cell), { 0, 0 }, std::nullopt });
	layers.push_back({ clothes.shirt(look.shirt, dir),
			   { Offset::SHIRT_X, Offset::SHIRT_Y + drop },
			   std::nullopt });
}

void FarmerCatalog::add_clothes_over_arms(SheetCell cell, common::Direction dir,
					  const Appearance &look,
					  std::vector<FarmerLayer> &layers) const
{
	int drop = head_drop(cell);
	layers.push_back({ clothes.hair(look.hair, dir),
			   { Offset::HAIR_X, Offset::HAIR_Y + drop },
			   hair_color(look) });

	if (clothes.has_accessory(look.accessory, dir)) {
		std::optional<SDL2pp::Color> tint;
		if (clothes.takes_hair_color(look.accessory))
			tint = hair_color(look);
		layers.push_back(
			{ clothes.accessory(look.accessory, dir),
			  { Offset::ACCESSORY_X, Offset::ACCESSORY_Y + drop },
			  tint });
	}

	if (clothes.has_hat(look.hat)) {
		layers.push_back({ clothes.hat(look.hat, dir),
				   { Offset::HAT_X, Offset::HAT_Y + drop },
				   std::nullopt });
	}
}

Sprite FarmerCatalog::held_tool(const std::string &sheet,
				const SheetRect &rect) const
{
	return factory.from_rect(sheet,
				 SDL2pp::Rect(rect.x, rect.y, rect.w, rect.h));
}
