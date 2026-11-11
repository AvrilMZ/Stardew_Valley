#include "map_view.h"

#include "client/src/view/sprite_layout.h"
#include "client/src/view/sprite_sizes.h"

using Tiles::PX_PER_TILE;
using Tiles::tile_to_px;

MapView::MapView(SDL2pp::Renderer &sdl_renderer, SpriteFactory &sprites)
	: renderer(sdl_renderer)
	, grass(sprites.tile(Sheets::GROUND, SpriteSizes::Ground::GRASS.col,
			     SpriteSizes::Ground::GRASS.row))
{
}

int MapView::width_px() const
{
	return tile_to_px(MAP_W_TILES);
}

int MapView::height_px() const
{
	return tile_to_px(MAP_H_TILES);
}

void MapView::draw(const Camera &camera)
{
	TileRange range = camera.tiles_in_search_area(PX_PER_TILE);
	for (int ty = range.first_y; ty <= range.last_y; ++ty)
		for (int tx = range.first_x; tx <= range.last_x; ++tx)
			draw_tile(tx, ty, camera);
}

void MapView::draw_tile(int tx, int ty, const Camera &camera)
{
	SDL2pp::Rect world =
		Tiles::place_at(grass, tile_to_px(tx), tile_to_px(ty));
	if (!camera.is_visible(world))
		return;

	renderer.Copy(grass.texture.get(), grass.src, camera.to_screen(world));
}
