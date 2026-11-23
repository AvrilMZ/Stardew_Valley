#include "crop_view.h"

#include "client/src/view/sprite_layout.h"

namespace Crops = SpriteSizes::Crops;
using Tiles::tile_to_px;

CropView::CropView(Canvas &canvas, const CropCatalog &catalog)
	: canvas(canvas)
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
	Sprite soil = catalog.soil(!tile.needs_water);
	return Drawable(soil, soil_rect(tile, soil));
}

Drawable CropView::crop_of(const TilledTile &tile) const
{
	Sprite crop = catalog.crop(tile.crop_id, tile.stage);
	return Drawable(crop, crop_rect(tile, crop));
}

void CropView::draw_on_screen(const Drawable &item, const Camera &camera)
{
	if (!camera.is_visible(item.dst))
		return;
	Drawable on_screen = item;
	on_screen.dst = camera.to_screen(item.dst);
	canvas.draw(on_screen);
}

void CropView::draw_soil(const MapState &map, const Camera &camera)
{
	for (const TilledTile &tile : map.get_tilled_tiles()) {
		draw_on_screen(soil_of(tile), camera);
		if (is_flat_crop(tile)) {
			draw_on_screen(crop_of(tile), camera);
		}
	}
}

void CropView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const TilledTile &tile : map.get_tilled_tiles()) {
		if (is_tall_crop(tile)) {
			out.push_back(crop_of(tile));
		}
	}
}
