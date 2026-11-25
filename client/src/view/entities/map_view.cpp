#include "map_view.h"

#include "client/src/view/sprite_layout.h"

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

	add_layer(map, map.get_tiles(), ground);
	add_layer(map, map.get_overlays(), ground);
	add_layer(map, map.get_elements(), elements, true);
}

void MapView::add_layer(const MapState &map, const std::vector<MapTile> &layer,
			std::vector<Drawable> &out, const bool with_hitbox)
{
	for (const MapTile &tile : layer) {
		MapSheet sheet = map.sheet_of(tile);
		if (!catalog.has_sheet(sheet)) {
			continue;
		}
		out.push_back(to_drawable(sheet, tile, with_hitbox));
	}
}

Drawable MapView::to_drawable(MapSheet sheet, const MapTile &tile,
			      const bool with_hitbox) const
{
	Sprite sprite = catalog.tile(sheet, tile);
	SDL2pp::Rect dst = Tiles::place_at(sprite,
					   tile_to_px(tile.coordinate.x),
					   tile_to_px(tile.coordinate.y));
	Drawable drawable(sprite, dst);
	if (with_hitbox) {
		drawable.hitbox = SDL2pp::Rect(
			tile_to_px(tile.coordinate.x +
				   static_cast<int>(tile.footprint_offset_x)),
			tile_to_px(tile.coordinate.y +
				   static_cast<int>(tile.footprint_offset_y)),
			static_cast<int>(tile.footprint_width) *
				Tiles::PX_PER_TILE,
			static_cast<int>(tile.footprint_height) *
				Tiles::PX_PER_TILE);
	}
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
