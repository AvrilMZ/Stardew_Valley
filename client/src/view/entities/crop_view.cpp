#include "crop_view.h"

#include "client/src/view/sprite_layout.h"

namespace Crops = SpriteSizes::Crops;
using Tiles::tile_to_px;

CropView::CropView(SDL2pp::Renderer &renderer, const CropCatalog &catalog)
	: renderer(renderer)
	, catalog(catalog)
{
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

void CropView::draw_soil(const MapState &map, const Camera &camera)
{
	for (const TilledTile &tile : map.get_tilled_tiles()) {
		Sprite soil = catalog.soil(!tile.needs_water);
		SDL2pp::Rect dst = soil_rect(tile, soil);
		if (!camera.is_visible(dst))
			continue;
		renderer.Copy(soil.texture.get(), soil.src,
			      camera.to_screen(dst));

		if (catalog.has_crop(tile.crop_id) &&
		    tile.stage < Crops::FLAT_STAGES) {
			Sprite crop = catalog.crop(tile.crop_id, tile.stage);
			renderer.Copy(crop.texture.get(), crop.src,
				      camera.to_screen(crop_rect(tile, crop)));
		}
	}
}

void CropView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const TilledTile &tile : map.get_tilled_tiles()) {
		if (!catalog.has_crop(tile.crop_id) ||
		    tile.stage < Crops::FLAT_STAGES)
			continue;
		Sprite crop = catalog.crop(tile.crop_id, tile.stage);
		out.push_back(Drawable{ crop, crop_rect(tile, crop) });
	}
}
