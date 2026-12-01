#include "world_map_layout.h"

#include <algorithm>
#include <vector>

#include "client/src/view/HUD/world_map/world_map_constants.h"
#include "common/config.h"

using Layout::WorldMap::GAP_PX;
using Layout::WorldMap::PADDING_PX;
using Layout::WorldMap::SCREEN_MARGIN_PX;

WorldMapLayout::WorldMapLayout()
	: screen(0, 0)
	, STAND_INS({
		  { MapType::Cavern, PointOfInterestKind::DungeonEntrance },
		  { MapType::HomeInterior, PointOfInterestKind::Cabin },
	  })
{
}

double WorldMapLayout::scale() const
{
	int tiles_w = farm->width + town->width;
	int tiles_h = std::max(farm->height, town->height);
	int room_w = screen.x - 2 * (SCREEN_MARGIN_PX + PADDING_PX) - GAP_PX;
	int room_h = screen.y - 2 * (SCREEN_MARGIN_PX + PADDING_PX);
	return std::min(static_cast<double>(room_w) / tiles_w,
			static_cast<double>(room_h) / tiles_h);
}

std::optional<SDL2pp::Rect> WorldMapLayout::rect_of(uint16_t map_id) const
{
	if (map_id == farm->id) {
		return farm_rect();
	}
	if (map_id == town->id) {
		return town_rect();
	}
	return std::nullopt;
}

std::optional<MapType> WorldMapLayout::type_of(uint16_t map_id) const
{
	auto map = std::find_if(maps.begin(), maps.end(),
				[map_id](const MapInfo &info) {
					return info.id == map_id;
				});
	if (map == maps.end()) {
		return std::nullopt;
	}
	return map->type;
}

SDL2pp::Point WorldMapLayout::tile_on_screen(const SDL2pp::Rect &map,
					     double tile_x, double tile_y) const
{
	double px = scale();
	return SDL2pp::Point(map.x + static_cast<int>((tile_x + 0.5) * px),
			     map.y + static_cast<int>((tile_y + 0.5) * px));
}

std::optional<SDL2pp::Point>
WorldMapLayout::first_point_on_screen(PointOfInterestKind kind) const
{
	auto point = std::find_if(points.begin(), points.end(),
				  [kind](const PointOfInterest &candidate) {
					  return candidate.kind == kind;
				  });
	if (point == points.end()) {
		return std::nullopt;
	}
	return point_on_screen(*point);
}

void WorldMapLayout::update(const std::vector<MapInfo> &new_maps,
			    const std::vector<PointOfInterest> &new_points,
			    const SDL2pp::Point &screen_size)
{
	maps = new_maps;
	points = new_points;
	screen = screen_size;
	farm.reset();
	town.reset();
	for (const MapInfo &map : maps) {
		if (map.type == MapType::Farm && !farm.has_value()) {
			farm = map;
		} else if (map.type == MapType::Town && !town.has_value()) {
			town = map;
		}
	}
}

bool WorldMapLayout::ready() const
{
	return farm.has_value() && town.has_value();
}

uint16_t WorldMapLayout::farm_id() const
{
	return farm->id;
}

uint16_t WorldMapLayout::town_id() const
{
	return town->id;
}

// Both maps side by side, centered on the screen.
SDL2pp::Rect WorldMapLayout::panel() const
{
	double px = scale();
	int maps_w = static_cast<int>((farm->width + town->width) * px);
	int maps_h =
		static_cast<int>(std::max(farm->height, town->height) * px);
	int w = maps_w + GAP_PX + 2 * PADDING_PX;
	int h = maps_h + 2 * PADDING_PX;
	return SDL2pp::Rect((screen.x - w) / 2, (screen.y - h) / 2, w, h);
}

SDL2pp::Rect WorldMapLayout::farm_rect() const
{
	SDL2pp::Rect area = panel();
	double px = scale();
	return SDL2pp::Rect(area.x + PADDING_PX, area.y + PADDING_PX,
			    static_cast<int>(farm->width * px),
			    static_cast<int>(farm->height * px));
}

SDL2pp::Rect WorldMapLayout::town_rect() const
{
	SDL2pp::Rect left = farm_rect();
	double px = scale();
	return SDL2pp::Rect(left.x + left.w + GAP_PX, left.y,
			    static_cast<int>(town->width * px),
			    static_cast<int>(town->height * px));
}

std::optional<SDL2pp::Point>
WorldMapLayout::point_on_screen(const PointOfInterest &point) const
{
	std::optional<SDL2pp::Rect> map = rect_of(point.map_id);
	if (!map.has_value()) {
		return std::nullopt;
	}
	return tile_on_screen(map.value(), point.coordinate.x,
			      point.coordinate.y);
}

std::optional<SDL2pp::Rect>
WorldMapLayout::tiles_on_screen(uint16_t map_id,
				const SDL2pp::Rect &tiles) const
{
	std::optional<SDL2pp::Rect> map = rect_of(map_id);
	if (!map.has_value()) {
		return std::nullopt;
	}
	double px = scale();
	return SDL2pp::Rect(map->x + static_cast<int>(tiles.x * px),
			    map->y + static_cast<int>(tiles.y * px),
			    static_cast<int>(tiles.w * px),
			    static_cast<int>(tiles.h * px));
}

// Positions come in units; maps are measured in tiles.
SDL2pp::Point
WorldMapLayout::units_on_screen(const SDL2pp::Rect &map,
				const math::Coordinate &units) const
{
	return tile_on_screen(map,
			      static_cast<double>(units.x) / UNITS_PER_TILE,
			      static_cast<double>(units.y) / UNITS_PER_TILE);
}

std::optional<SDL2pp::Point>
WorldMapLayout::stand_in_on_screen(uint16_t map_id) const
{
	std::optional<MapType> type = type_of(map_id);
	if (!type.has_value()) {
		return std::nullopt;
	}
	auto stand_in = STAND_INS.find(type.value());
	if (stand_in == STAND_INS.end()) {
		return std::nullopt;
	}
	return first_point_on_screen(stand_in->second);
}

std::optional<SDL2pp::Point>
WorldMapLayout::player_on_screen(const PlayerLocation &location) const
{
	std::optional<SDL2pp::Rect> map = rect_of(location.map_id);
	if (!map.has_value()) {
		return stand_in_on_screen(location.map_id);
	}
	return units_on_screen(map.value(), location.coordinate);
}
