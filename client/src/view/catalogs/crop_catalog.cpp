#include "crop_catalog.h"

#include <algorithm>

#include "client/src/view/sprite_layout.h"

namespace Crops = SpriteSizes::Crops;
namespace Ground = SpriteSizes::Ground;
namespace Emotes = SpriteSizes::Emotes;

CropCatalog::CropCatalog(SpriteFactory &factory)
	: factory(factory)
{
}

Sprite CropCatalog::soil(bool watered) const
{
	SpriteSizes::SheetCell cell = watered ? Ground::WATERED :
						Ground::TILLED;
	return factory.tile(Sheets::GROUND, cell.col, cell.row);
}

bool CropCatalog::has_crop(const std::string &crop_id) const
{
	return Crops::FRAMES.find(crop_id) != Crops::FRAMES.end();
}

Sprite CropCatalog::crop(const std::string &crop_id, uint8_t stage) const
{
	const Crops::CropFrames &frames = Crops::FRAMES.at(crop_id);
	int last = Crops::STAGES - 1;
	int frame = frames.stage_frames[std::min<int>(stage, last)];
	SDL2pp::Rect src(frames.origin.x + frame * Crops::FRAME_W,
			 frames.origin.y, Crops::FRAME_W, Crops::FRAME_H);
	return factory.from_rect(Sheets::CROPS, src);
}

Sprite CropCatalog::water_drop(int frame) const
{
	return factory.tile(Sheets::EMOTES, frame, Emotes::WATER_ROW);
}
