#include "map_view.h"

#include "sprite_layout.h"

static const SDL2pp::Rect GRASS_SRC(32, 32, TILE_PX, TILE_PX);

MapView::MapView(SDL2pp::Renderer &sdl_renderer,
		 TextureManager &texture_manager)
	: renderer(sdl_renderer)
	, textures(texture_manager)
{
}

int MapView::width_px() const
{
	return MAP_W_TILES * TILE_PX * SCALE;
}

int MapView::height_px() const
{
	return MAP_H_TILES * TILE_PX * SCALE;
}

void MapView::draw(const Camera &camera)
{
	TileRange range = camera.tiles_in_search_area(TILE_PX * SCALE);
	for (int ty = range.first_y; ty <= range.last_y; ++ty)
		for (int tx = range.first_x; tx <= range.last_x; ++tx)
			draw_tile(tx, ty, camera);
}

void MapView::draw_tile(int tx, int ty, const Camera &camera)
{
	const int tile = TILE_PX * SCALE;
	SDL2pp::Rect world(tx * tile, ty * tile, tile, tile);
	if (!camera.is_visible(world))
		return;

	renderer.Copy(textures.get(GROUND_TILESET), GRASS_SRC,
		      camera.to_screen(world));
}
