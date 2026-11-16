#include "mineral_view.h"

#include "client/src/view/sprite_layout.h"

using Tiles::PX_PER_TILE;
using Tiles::tile_to_px;

MineralView::MineralView(const MineralCatalog &catalog)
	: catalog(catalog)
{
}

SDL2pp::Rect MineralView::mineral_rect(const MineralTile &tile,
				       const Sprite &rock) const
{
	return Tiles::place_on_feet(
		rock, tile_to_px(tile.coordinate.x) + PX_PER_TILE / 2,
		tile_to_px(tile.coordinate.y + 1));
}

void MineralView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const MineralTile &tile : map.get_mineral_tiles()) {
		if (!catalog.has_mineral(tile.mineral_id)) {
			continue;
		}
		Sprite mineral = catalog.rock(tile.mineral_id);
		out.push_back(Drawable{ mineral, mineral_rect(tile, mineral) });
	}
}
