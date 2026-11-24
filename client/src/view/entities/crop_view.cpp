#include "crop_view.h"

#include "client/src/view/sprite_layout.h"

namespace Crops = SpriteSizes::Crops;
namespace Emotes = SpriteSizes::Emotes;
using Tiles::tile_to_px;

CropView::CropView(const CropCatalog &catalog)
	: catalog(catalog)
	, drop_anim(Emotes::WATER_FRAMES, Emotes::STEP_MS, FPS)
{
}

void CropView::update(uint64_t it)
{
	drop_anim.update(it);
}

SDL2pp::Rect CropView::soil_rect(const TilledTile &tile,
				 const Sprite &soil) const
{
	return Tiles::place_at(soil, tile_to_px(tile.coordinate.x),
			       tile_to_px(tile.coordinate.y));
}

SDL2pp::Rect CropView::crop_rect(const TilledTile &tile,
				 const Sprite &crop) const
{
	SDL2pp::Rect dst =
		Tiles::place_at(crop, tile_to_px(tile.coordinate.x), 0);
	dst.y = tile_to_px(tile.coordinate.y + 1) - dst.h;
	return dst;
}

bool CropView::is_flat_crop(const TilledTile &tile) const
{
	return catalog.has_crop(tile.crop_id) &&
	       tile.stage < Crops::FLAT_STAGES;
}

bool CropView::is_tall_crop(const TilledTile &tile) const
{
	return catalog.has_crop(tile.crop_id) &&
	       tile.stage >= Crops::FLAT_STAGES;
}

Drawable CropView::soil_of(const TilledTile &tile) const
{
	Sprite soil = catalog.soil(tile.watered);
	return Drawable(soil, soil_rect(tile, soil));
}

Drawable CropView::crop_of(const TilledTile &tile) const
{
	Sprite crop = catalog.crop(tile.crop_id, tile.stage);
	return Drawable(crop, crop_rect(tile, crop));
}

Drawable CropView::drop_of(const TilledTile &tile) const
{
	Sprite drop = catalog.water_drop(drop_anim.current_frame());
	SDL2pp::Rect dst =
		Tiles::place_at(drop, tile_to_px(tile.coordinate.x), 0);
	dst.y = tile_to_px(tile.coordinate.y) - dst.h;
	Drawable item(drop, dst);
	item.sort_y = tile_to_px(tile.coordinate.y + 1) + 1;
	return item;
}

void CropView::collect_soil(const MapState &map,
			    std::vector<Drawable> &out) const
{
	for (const TilledTile &tile : map.get_tilled_tiles()) {
		out.push_back(soil_of(tile));
		if (is_flat_crop(tile)) {
			out.push_back(crop_of(tile));
		}
	}
}

void CropView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const TilledTile &tile : map.get_tilled_tiles()) {
		if (is_tall_crop(tile)) {
			out.push_back(crop_of(tile));
		}
		if (tile.needs_water) {
			out.push_back(drop_of(tile));
		}
	}
}
