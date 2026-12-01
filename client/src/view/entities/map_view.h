#ifndef __MAP_VIEW_H__
#define __MAP_VIEW_H__

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/map_state.h"
#include "client/src/view/render/camera.h"
#include "client/src/view/render/drawable.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/decoration_catalog.h"
#include "client/src/view/catalogs/map_catalog.h"
#include "common/map_sheet.h"

// Draws the world map.
// The ground (tiles and overlays) is drawn below everything, and the elements
// (trees, cabins, walls) are given to the ZRenderer to be sorted with players.
class MapView {
    private:
	using MapTile = Protocol::Server::Message::DTO::MapTile;
	using MapElementTile = Protocol::Server::Message::DTO::MapElementTile;

	Canvas &canvas;
	const MapCatalog &catalog;
	const DecorationCatalog &decorations;
	std::vector<Drawable> ground;
	std::vector<Drawable> elements;
	// Furniture placed by the players, apart from the elements because its
	// tile is the bottom of the sprite and not the top.
	std::vector<Drawable> placed;
	int width_tiles;
	int height_tiles;

	void add_layer(const MapState &map, const std::vector<MapTile> &layer,
		       std::vector<Drawable> &out, bool single_tile);
	Drawable to_drawable(MapSheet sheet, const MapTile &tile,
			     bool single_tile) const;
	Drawable to_drawable(MapSheet sheet,
			     const MapElementTile &element) const;
	// Furniture placed by the players: the server only sends its item.
	void add_decoration(const MapElementTile &element);

	MapView(const MapView &) = delete;
	MapView &operator=(const MapView &) = delete;

    public:
	MapView(Canvas &canvas, const MapCatalog &catalog,
		const DecorationCatalog &decorations);

	void set_map(const MapState &map);

	int width_px() const;
	int height_px() const;

	// Tiles and overlays, drawn below everything.
	const std::vector<Drawable> &get_ground() const;
	const std::vector<Drawable> &get_elements() const;
	const std::vector<Drawable> &get_decorations() const;

	void draw_ground(const Camera &camera);
};

#endif // __MAP_VIEW_H__
