#include "world_map_view.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

using Layout::WorldMap::BORDER_PX;
using Layout::WorldMap::CELL_PX;
using Layout::WorldMap::HOVER_PX;
using Layout::WorldMap::ICON_PX;
using Layout::WorldMap::MERCHANT_RADIUS;
using Layout::WorldMap::OUTLINE_CELLS;
using Layout::WorldMap::PLAYER_RADIUS;
using Layout::WorldMap::PLAYER_SPREAD_PX;

WorldMapView::WorldMapView(Canvas &canvas, SDL2pp::Font &tooltip_font,
			   const HudCatalog &hud, const MapCatalog &maps,
			   const DecorationCatalog &decorations)
	: canvas(canvas)
	, hud(hud)
	, maps(maps)
	, decorations(decorations)
	, tooltip(canvas, tooltip_font)
	, shown(false)
	, POINT_ADDERS({
		  { PointLook::MARKER,
		    [this](const WorldMapState &world_map,
			   const PointOfInterest &point) {
			    add_marker(world_map, point);
		    } },
		  { PointLook::ICON,
		    [this](const WorldMapState &world_map,
			   const PointOfInterest &point) {
			    add_icon(world_map, point);
		    } },
		  { PointLook::BUILDING,
		    [this](const WorldMapState &world_map,
			   const PointOfInterest &point) {
			    add_building(world_map, point);
		    } },
	  })
{
}

std::string WorldMapView::name_of(const PointOfInterest &point) const
{
	auto text = WorldMapText::POINTS.find(point.kind);
	return text == WorldMapText::POINTS.end() ? point.name : text->second;
}

std::string WorldMapView::name_of(const PlayersState &players,
				  uint16_t id) const
{
	return players.has_character(id) ? players.character_of(id).name : "";
}

SDL2pp::Rect WorldMapView::around(const SDL2pp::Point &center) const
{
	return SDL2pp::Rect(center.x - HOVER_PX, center.y - HOVER_PX,
			    2 * HOVER_PX, 2 * HOVER_PX);
}

SDL2pp::Rect WorldMapView::footprint_of(const MapElementTile &element) const
{
	return SDL2pp::Rect(
		element.tile.coordinate.x +
			static_cast<int>(element.footprint_offset_x),
		element.tile.coordinate.y +
			static_cast<int>(element.footprint_offset_y),
		static_cast<int>(element.footprint_width),
		static_cast<int>(element.footprint_height));
}

std::optional<SDL2pp::Rect>
WorldMapView::building_tiles(const WorldMapState &world_map,
			     const PointOfInterest &point) const
{
	if (!world_map.has_preview(point.map_id)) {
		return std::nullopt;
	}
	SDL2pp::Point tile(point.coordinate.x, point.coordinate.y);
	std::optional<SDL2pp::Rect> biggest;
	for (const MapElementTile &element :
	     world_map.preview_of(point.map_id).get_elements()) {
		SDL2pp::Rect footprint = footprint_of(element);
		bool bigger = !biggest.has_value() ||
			      footprint.w * footprint.h >
				      biggest.value().w * biggest.value().h;
		if (footprint.Contains(tile) && bigger) {
			biggest = footprint;
		}
	}
	return biggest;
}

void WorldMapView::add_marker(const WorldMapState &,
			      const PointOfInterest &point)
{
	std::optional<SDL2pp::Point> center = layout.point_on_screen(point);
	if (!center.has_value()) {
		return;
	}
	markers.push_back(Marker{ center.value(), MERCHANT_RADIUS,
				  WorldMapStyle::MERCHANT });
	places.push_back(Place{ around(center.value()), name_of(point) });
}

void WorldMapView::add_icon(const WorldMapState &, const PointOfInterest &point)
{
	std::optional<SDL2pp::Point> center = layout.point_on_screen(point);
	if (!center.has_value()) {
		return;
	}
	const SDL2pp::Point &spot = center.value();
	SDL2pp::Rect area(spot.x - ICON_PX / 2, spot.y - ICON_PX / 2, ICON_PX,
			  ICON_PX);
	icons.emplace_back(hud.point_icon(point.kind), area);
	places.push_back(Place{ area, name_of(point) });
}

void WorldMapView::add_building(const WorldMapState &world_map,
				const PointOfInterest &point)
{
	std::optional<SDL2pp::Rect> tiles = building_tiles(world_map, point);
	std::optional<SDL2pp::Rect> area;
	if (tiles.has_value()) {
		area = layout.tiles_on_screen(point.map_id, tiles.value());
	} else if (std::optional<SDL2pp::Point> center =
			   layout.point_on_screen(point)) {
		area = around(center.value());
	}
	if (area.has_value()) {
		places.push_back(Place{ area.value(), name_of(point) });
	}
}

void WorldMapView::add_points(const WorldMapState &world_map)
{
	for (const PointOfInterest &point : world_map.get_points()) {
		auto look = WorldMapStyle::POINT_LOOKS.find(point.kind);
		if (look != WorldMapStyle::POINT_LOOKS.end()) {
			POINT_ADDERS.at(look->second)(world_map, point);
		}
	}
}

SDL2pp::Point WorldMapView::spread(const SDL2pp::Point &center,
				   SpotCounts &on_spot) const
{
	int &before = on_spot[{ center.x, center.y }];
	SDL2pp::Point spot(center.x + before * PLAYER_SPREAD_PX, center.y);
	++before;
	return spot;
}

SDL2pp::Color WorldMapView::color_of(const PlayersState &players,
				     uint16_t id) const
{
	return players.is_local(id) ? WorldMapStyle::LOCAL_PLAYER :
				      WorldMapStyle::OTHER_PLAYER;
}

void WorldMapView::add_player(const PlayersState &players, uint16_t id,
			      const SDL2pp::Point &spot)
{
	markers.push_back(Marker{ spot, PLAYER_RADIUS, color_of(players, id) });
	places.push_back(Place{ around(spot), name_of(players, id) });
}

void WorldMapView::add_players(const WorldState &state)
{
	const PlayersState &players = state.players();
	SpotCounts on_spot;
	for (const PlayerLocation &location :
	     state.world_map().get_locations()) {
		std::optional<SDL2pp::Point> center =
			layout.player_on_screen(location);
		if (center.has_value()) {
			add_player(players, location.id,
				   spread(center.value(), on_spot));
		}
	}
}

// Iterated in reverse order, so the last ones are drawn in front.
std::optional<WorldMapView::Place>
WorldMapView::place_at(const SDL2pp::Point &mouse) const
{
	auto found = std::find_if(places.rbegin(), places.rend(),
				  [&mouse](const Place &place) {
					  return place.area.Contains(mouse);
				  });
	if (found == places.rend()) {
		return std::nullopt;
	}
	return *found;
}

// Draws disc used to mark players and merchants.
void WorldMapView::draw_disc(const SDL2pp::Point &center, int radius,
			     const SDL2pp::Color &color)
{
	double reach = radius + 0.5;
	for (int row = -radius; row <= radius; ++row) {
		int half =
			static_cast<int>(std::sqrt(reach * reach - row * row));
		canvas.fill(
			SDL2pp::Rect(center.x - half * CELL_PX - CELL_PX / 2,
				     center.y + row * CELL_PX - CELL_PX / 2,
				     (2 * half + 1) * CELL_PX, CELL_PX),
			color);
	}
}

void WorldMapView::draw_marker(const Marker &marker)
{
	draw_disc(marker.center, marker.radius + OUTLINE_CELLS,
		  WorldMapStyle::OUTLINE);
	draw_disc(marker.center, marker.radius, marker.color);
}

void WorldMapView::draw_map(const SDL2pp::Rect &area, uint16_t map_id,
			    const SDL2pp::Color &plain)
{
	canvas.fill(SDL2pp::Rect(area.x - BORDER_PX, area.y - BORDER_PX,
				 area.w + 2 * BORDER_PX,
				 area.h + 2 * BORDER_PX),
		    WorldMapStyle::OUTLINE);
	auto miniature = miniatures.find(map_id);
	if (miniature != miniatures.end() && miniature->second.ready()) {
		miniature->second.draw(area);
	} else {
		canvas.fill(area, plain);
	}
}

void WorldMapView::set_previews(const WorldMapState &world_map)
{
	for (const auto &[map_id, preview] : world_map.get_previews()) {
		if (!preview.has_changed()) {
			continue;
		}
		MapMiniature &miniature =
			miniatures
				.try_emplace(map_id, canvas, maps, decorations)
				.first->second;
		miniature.render(preview);
	}
}

void WorldMapView::update(const WorldState &state,
			  const SDL2pp::Point &screen_size)
{
	const WorldMapState &world_map = state.world_map();
	shown = world_map.is_open();
	icons.clear();
	markers.clear();
	places.clear();
	if (!shown) {
		return;
	}
	layout.update(world_map.get_maps(), world_map.get_points(),
		      screen_size);
	if (!layout.ready()) {
		return;
	}
	add_points(world_map);
	add_players(state);
}

// Over the top of the place, so it doesn't cover it.
void WorldMapView::hover(const SDL2pp::Point &mouse)
{
	std::optional<Place> found = place_at(mouse);
	if (!found.has_value() || found.value().name.empty()) {
		tooltip.hide();
		return;
	}
	const Place &place = found.value();
	tooltip.show(place.name, SDL2pp::Point(place.area.x + place.area.w / 2,
					       place.area.y));
}

void WorldMapView::draw()
{
	if (!shown || !layout.ready()) {
		return;
	}
	hud.panel().draw(canvas, layout.panel());
	draw_map(layout.farm_rect(), layout.farm_id(), WorldMapStyle::FARM);
	draw_map(layout.town_rect(), layout.town_id(), WorldMapStyle::TOWN);
	for (const Drawable &icon : icons) {
		canvas.draw(icon);
	}
	for (const Marker &marker : markers) {
		draw_marker(marker);
	}
	tooltip.draw();
}
