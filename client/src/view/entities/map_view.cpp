#include "map_view.h"

#include "client/src/view/sprite_layout.h"
#include <algorithm>

using Tiles::tile_to_px;

MapView::MapView(SDL2pp::Renderer &sdl_renderer, SpriteFactory &sprites)
	: renderer(sdl_renderer)
	, factory(sprites)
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
	add_layer(map, map.get_elements(), elements, false);
}

void MapView::add_layer(const MapState &map, const std::vector<MapTile> &layer,
			std::vector<Drawable> &out, bool single_tile)
{
	for (const MapTile &tile : layer) {
		MapSheet sheet = map.sheet_of(tile);
		if (sheet == MapSheet::NONE)
			continue;
		out.push_back(to_drawable(sheet, tile, single_tile));
	}
}

Drawable MapView::to_drawable(MapSheet sheet, const MapTile &tile,
			      bool single_tile)
{
	int w = static_cast<int>(tile.sprite_width);
	int h = static_cast<int>(tile.sprite_height);
	if (single_tile) {
		w = std::min(w, Tiles::TILE_PX);
		h = std::min(h, Tiles::TILE_PX);
	}
	SDL2pp::Rect src(static_cast<int>(tile.sprite_x),
			 static_cast<int>(tile.sprite_y), w, h);
	Sprite sprite = factory.from_rect(Sheets::MAP.at(sheet), src);
	SDL2pp::Rect dst = Tiles::place_at(sprite,
					   tile_to_px(tile.coordinate.x),
					   tile_to_px(tile.coordinate.y));
	Drawable drawable{ sprite, dst };
	if (!single_tile && sheet == MapSheet::WALLS_AND_FLOORS) {
		drawable.sort_y = dst.y;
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
		if (!camera.is_visible(tile.dst))
			continue;
		renderer.Copy(tile.sprite.texture.get(), tile.sprite.src,
			      camera.to_screen(tile.dst));
	}
}
