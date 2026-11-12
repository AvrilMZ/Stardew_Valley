#include "farmer_catalog.h"
#include "client/src/view/sprite_layout.h"
#include "client/src/view/view_constants.h"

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

Sprite FarmerCatalog::body(int column, Direction dir) const
{
	int row = DIRECTION_TO_ROW.at(dir);
	SDL2pp::Rect src(column * Farmer::FRAME_W, row * Farmer::FRAME_H,
			 Farmer::FRAME_W, Farmer::FRAME_H);
	return factory.from_rect(Sheets::FARMER, src);
}

Sprite FarmerCatalog::arms(int column, Direction dir) const
{
	Sprite arms = body(column, dir);
	arms.src.x += Farmer::ARMS_OFFSET_PX;
	return arms;
}
