#include "map_geometry.h"

constexpr int EDITOR_TILE_SIZE = 16;

int MapGeometry::cells_for(const int pixels)
{
	// Una celda parcial cuenta como una celda completa.
	int extra = 0;
	if (pixels % EDITOR_TILE_SIZE != 0) {
		extra = 1;
	}
	return pixels / EDITOR_TILE_SIZE + extra;
}

bool MapGeometry::covers(const MapEntity &entity, int x, int y)
{
	return x >= entity.x &&
	       x < entity.x + cells_for(entity.tile.sprite_width) &&
	       y >= entity.y &&
	       y < entity.y + cells_for(entity.tile.sprite_height);
}

void MapGeometry::base_rect(const Tile &tile, int place_x, int place_y,
			    int &x, int &y, int &width, int &height)
{
	const int columns = cells_for(tile.sprite_width);
	const int rows = cells_for(tile.sprite_height);
	width = tile.collision.footprint_w;
	if (width < 1) {
		width = 1;
	}
	height = tile.collision.footprint_h;
	if (height < 1) {
		height = 1;
	}
	// Sin offset explícito la base va al pie del sprite, centrada.
	if (tile.collision.offset_x == 0 && tile.collision.offset_y == 0 &&
	    rows > 1) {
		x = place_x + (columns - width) / 2;
		y = place_y + rows - height;
		return;
	}
	x = place_x + tile.collision.offset_x;
	y = place_y + tile.collision.offset_y;
}
