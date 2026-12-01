#include "mineral_view.h"

#include "client/src/view/sprite_layout.h"
#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/tiles.h"

using Layout::Mining::ROCK_H_PX;
using Layout::Mining::ROCK_OFFSET_X_PX;
using Layout::Mining::ROCK_W_PX;
using Tiles::tile_to_px;

MineralView::MineralView(const MineralCatalog &catalog)
	: catalog(catalog)
{
}

SDL2pp::Rect MineralView::mineral_rect(const MineralTile &tile) const
{
	return SDL2pp::Rect(tile_to_px(tile.coordinate.x) + ROCK_OFFSET_X_PX,
			    tile_to_px(tile.coordinate.y + 1) - ROCK_H_PX,
			    ROCK_W_PX, ROCK_H_PX);
}

void MineralView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const MineralTile &tile : map.get_mineral_tiles()) {
		if (!catalog.has_mineral(tile.mineral_id)) {
			continue;
		}
		Sprite mineral = catalog.rock(tile.mineral_id);
		out.push_back(Drawable{ mineral, mineral_rect(tile) });
	}
}
