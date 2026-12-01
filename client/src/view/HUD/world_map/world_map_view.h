#ifndef __WORLD_MAP_VIEW_H__
#define __WORLD_MAP_VIEW_H__

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/world_state.h"
#include "client/src/view/HUD/overlay/name_tag_view.h"
#include "client/src/view/HUD/world_map/map_miniature.h"
#include "client/src/view/HUD/world_map/world_map_layout.h"
#include "client/src/view/SDL/canvas.h"
#include "client/src/view/catalogs/decoration_catalog.h"
#include "client/src/view/catalogs/hud_catalog.h"
#include "client/src/view/catalogs/map_catalog.h"
#include "client/src/view/render/drawable.h"
#include "client/src/view/HUD/world_map/world_map_constants.h"

// The map of the whole world: a miniature of the farm and one of the town,
// side by side. Players and merchants have a round marker, the mines an
// icon, and the buildings nothing: they are already in the miniature. The
// name of whatever is under the mouse shows over it. Where each thing goes
// is up to WorldMapLayout.
class WorldMapView {
    private:
	using PointOfInterest = Protocol::Server::Message::DTO::PointOfInterest;
	using PlayerLocation = Protocol::Server::Message::DTO::PlayerLocation;
	using MapElementTile = Protocol::Server::Message::DTO::MapElementTile;
	using PointLook = WorldMapStyle::PointLook;
	using PointAdder = std::function<void(const WorldMapState &,
					      const PointOfInterest &)>;
	// How many players were already placed on each spot of the screen.
	using SpotCounts = std::map<std::pair<int, int>, int>;

	// A round mark on the map.
	struct Marker {
		SDL2pp::Point center;
		// In cells, without the outline.
		int radius;
		SDL2pp::Color color;
	};

	// Where the mouse shows a name.
	struct Place {
		SDL2pp::Rect area;
		std::string name;
	};

	Canvas &canvas;
	const HudCatalog &hud;
	WorldMapLayout layout;
	const MapCatalog &maps;
	const DecorationCatalog &decorations;
	// By map id: only the farm and the town have one.
	std::map<uint16_t, MapMiniature> miniatures;
	// Rebuilt every frame, from back to front.
	std::vector<Drawable> icons;
	std::vector<Marker> markers;
	std::vector<Place> places;
	NameTagView tooltip;
	bool shown;
	// How each kind of point is added, by how it looks.
	const std::map<PointLook, PointAdder> POINT_ADDERS;

	// Merchants are named after themselves; the rest, after what they are.
	std::string name_of(const PointOfInterest &point) const;
	std::string name_of(const PlayersState &players, uint16_t id) const;
	// Room around a spot to show its name.
	SDL2pp::Rect around(const SDL2pp::Point &center) const;
	SDL2pp::Rect footprint_of(const MapElementTile &element) const;
	// The tiles of the biggest element over the point, from the miniature.
	std::optional<SDL2pp::Rect>
	building_tiles(const WorldMapState &world_map,
		       const PointOfInterest &point) const;

	void add_marker(const WorldMapState &world_map,
			const PointOfInterest &point);
	void add_icon(const WorldMapState &world_map,
		      const PointOfInterest &point);
	// Without its shape, a small area around its center.
	void add_building(const WorldMapState &world_map,
			  const PointOfInterest &point);
	// The ones without a look in POINT_LOOKS are left out.
	void add_points(const WorldMapState &world_map);
	// Players on the same spot (like two in the caverns) are spread
	// sideways, one after the other.
	SDL2pp::Point spread(const SDL2pp::Point &center,
			     SpotCounts &on_spot) const;
	SDL2pp::Color color_of(const PlayersState &players, uint16_t id) const;
	// Its marker, and its name on hover.
	void add_player(const PlayersState &players, uint16_t id,
			const SDL2pp::Point &spot);
	void add_players(const WorldState &state);
	// The place in front under the mouse, if any.
	std::optional<Place> place_at(const SDL2pp::Point &mouse) const;

	// A round shape made of cells, like the pixels of the sprites.
	void draw_disc(const SDL2pp::Point &center, int radius,
		       const SDL2pp::Color &color);
	void draw_marker(const Marker &marker);
	// With a border. Plain until its miniature arrives.
	void draw_map(const SDL2pp::Rect &area, uint16_t map_id,
		      const SDL2pp::Color &plain);

	WorldMapView(const WorldMapView &) = delete;
	WorldMapView &operator=(const WorldMapView &) = delete;

    public:
	WorldMapView(Canvas &canvas, SDL2pp::Font &tooltip_font,
		     const HudCatalog &hud, const MapCatalog &maps,
		     const DecorationCatalog &decorations);

	// Draws again the miniature of each preview that changed.
	void set_previews(const WorldMapState &world_map);
	void update(const WorldState &state, const SDL2pp::Point &screen_size);
	// Shows the name of what is under the mouse. Goes after update.
	void hover(const SDL2pp::Point &mouse);
	void draw();

	~WorldMapView() = default;
};

#endif // __WORLD_MAP_VIEW_H__
