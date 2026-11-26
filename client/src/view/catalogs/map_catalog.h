#ifndef __MAP_CATALOG_H__
#define __MAP_CATALOG_H__

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "common/map_sheet.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"

// Sprite catalog for the tiles of the map: ground, overlays and elements.
class MapCatalog {
    private:
	using MapTile = Protocol::Server::Message::DTO::MapTile;

	SpriteFactory &factory;

	SDL2pp::Rect src_of(const MapTile &tile) const;

	MapCatalog(const MapCatalog &) = delete;
	MapCatalog &operator=(const MapCatalog &) = delete;

    public:
	explicit MapCatalog(SpriteFactory &factory);

	bool has_sheet(MapSheet sheet) const;
	Sprite tile(MapSheet sheet, const MapTile &tile) const;

	~MapCatalog() = default;
};

#endif // __MAP_CATALOG_H__
