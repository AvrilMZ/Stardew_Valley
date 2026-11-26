#include "map_view.h"

#include "client/src/view/sprite_layout.h"
#include <algorithm>

using Tiles::tile_to_px;

MapView::MapView(Canvas &canvas, const MapCatalog &catalog)
	: canvas(canvas)
	, catalog(catalog)
	, width_tiles(0)
	, height_tiles(0)
{
}

void MapView::set_map(const MapState &map)
{
	ground.clear();
	elements.clear();
	width_tiles = static_cast<int>(map.get_width());
	height_tiles = static_cast<int>(map.get_height());

	add_layer(map, map.get_tiles(), ground, true);
	add_layer(map, map.get_overlays(), ground, true);
	for (const MapElementTile &element : map.get_elements()) {
		MapSheet sheet = map.sheet_of(element.tile);
		if (!catalog.has_sheet(sheet)) {
			continue;
		}
		elements.push_back(to_drawable(sheet, element));
	}
}

void MapView::add_layer(const MapState &map, const std::vector<MapTile> &layer,
			std::vector<Drawable> &out, bool single_tile)
{
	for (const MapTile &tile : layer) {
		MapSheet sheet = map.sheet_of(tile);
		if (!catalog.has_sheet(sheet)) {
			continue;
		}
		out.push_back(to_drawable(sheet, tile, single_tile));
	}
}

Drawable MapView::to_drawable(MapSheet sheet, const MapTile &tile,
			      bool single_tile) const
{
	MapTile t = tile;
	if (single_tile) {
		t.sprite_width = std::min<int>(t.sprite_width, Tiles::TILE_PX);
		t.sprite_height =
			std::min<int>(t.sprite_height, Tiles::TILE_PX);
	}
	Sprite sprite = catalog.tile(sheet, t);
	SDL2pp::Rect dst = Tiles::place_at(sprite, tile_to_px(t.coordinate.x),
					   tile_to_px(t.coordinate.y));
	Drawable drawable(sprite, dst);
	if (!single_tile && sheet == MapSheet::WALLS_AND_FLOORS) {
		drawable.sort_y = dst.y;
	}
	return drawable;
}

Drawable MapView::to_drawable(MapSheet sheet,
			      const MapElementTile &element) const
{
	Drawable drawable = to_drawable(sheet, element.tile, false);
	drawable.hitbox = SDL2pp::Rect(
		tile_to_px(element.tile.coordinate.x +
			   static_cast<int>(element.footprint_offset_x)),
		tile_to_px(element.tile.coordinate.y +
			   static_cast<int>(element.footprint_offset_y)),
		static_cast<int>(element.footprint_width) * Tiles::PX_PER_TILE,
		static_cast<int>(element.footprint_height) *
			Tiles::PX_PER_TILE);
	return drawable;
}

int MapView::width_px() const
{
	return tile_to_px(width_tiles);
}

int MapView::height_px() const
{
	return tile_to_px(height_tiles);
}

const std::vector<Drawable> &MapView::get_elements() const
{
	return elements;
}

void MapView::draw_ground(const Camera &camera)
{
	for (const Drawable &tile : ground) {
		if (camera.is_visible(tile))
			canvas.draw(camera.project(tile));
	}
}
