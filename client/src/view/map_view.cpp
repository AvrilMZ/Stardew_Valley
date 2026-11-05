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
	SDL2pp::Rect world(tile_to_px(tx), tile_to_px(ty), PX_PER_TILE,
			   PX_PER_TILE);
	if (!camera.is_visible(world))
		return;

	renderer.Copy(textures.get(GROUND_TILESET), GRASS_SRC,
		      camera.to_screen(world));
}
