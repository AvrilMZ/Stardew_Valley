#include "farmer_catalog.h"
#include "client/src/view/sprite_layout.h"

namespace Farmer = SpriteSizes::Farmer;

FarmerCatalog::FarmerCatalog(SpriteFactory &factory)
	: factory(factory)
	, DIRECTION_TO_ROW({
		  { Direction::DOWN, 0 },
		  { Direction::RIGHT, 1 },
		  { Direction::LEFT, 1 },
		  { Direction::UP, 2 },
	  })
{
}

int FarmerCatalog::row_of(Direction dir) const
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

Sprite FarmerCatalog::body(int column, Direction dir) const
{
	return body_at({ column, row_of(dir) });
}

Sprite FarmerCatalog::arms(int column, Direction dir) const
{
	return arms_at({ column, row_of(dir) });
}

Sprite FarmerCatalog::held_tool(const std::string &sheet,
				const SheetRect &rect) const
{
	return factory.from_rect(sheet,
				 SDL2pp::Rect(rect.x, rect.y, rect.w, rect.h));
}
