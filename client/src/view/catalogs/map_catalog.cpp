#include "map_catalog.h"

#include "client/src/view/constants/sheets.h"

MapCatalog::MapCatalog(SpriteFactory &factory)
	: factory(factory)
{
}

SDL2pp::Rect MapCatalog::src_of(const MapTile &tile) const
{
	return SDL2pp::Rect(static_cast<int>(tile.sprite_x),
			    static_cast<int>(tile.sprite_y),
			    static_cast<int>(tile.sprite_width),
			    static_cast<int>(tile.sprite_height));
}

bool MapCatalog::has_sheet(MapSheet sheet) const
{
	return Sheets::MAP.find(sheet) != Sheets::MAP.end();
}

Sprite MapCatalog::tile(MapSheet sheet, const MapTile &tile) const
{
	return factory.from_rect(Sheets::MAP.at(sheet), src_of(tile));
}
