#ifndef __WORLD_MAP_LAYOUT_H__
#define __WORLD_MAP_LAYOUT_H__

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map/map_type.h"
#include "common/math/coordinate.h"
#include "common/map/point_of_interest_kind.h"
#include "common/protocol/server/message/dto/map_info_dto.h"
#include "common/protocol/server/message/dto/map_player_location_dto.h"
#include "common/protocol/server/message/dto/map_point_dto.h"

// Where everything of the world map goes on screen: the farm and the town
// side by side.
class WorldMapLayout {
    private:
	using MapInfo = Protocol::Server::Message::DTO::MapInfo;
	using PointOfInterest = Protocol::Server::Message::DTO::PointOfInterest;
	using PlayerLocation = Protocol::Server::Message::DTO::PlayerLocation;

	std::optional<MapInfo> farm;
	std::optional<MapInfo> town;
	std::vector<MapInfo> maps;
	std::vector<PointOfInterest> points;
	SDL2pp::Point screen;
	// The players of a map that isn't drawn go to this point instead: the
	// caverns to the dungeon entrance and the homes to a cabin.
	const std::map<MapType, PointOfInterestKind> STAND_INS;

	double scale() const;
	std::optional<SDL2pp::Rect> rect_of(uint16_t map_id) const;
	std::optional<MapType> type_of(uint16_t map_id) const;

	SDL2pp::Point tile_on_screen(const SDL2pp::Rect &map, double tile_x,
				     double tile_y) const;
	std::optional<SDL2pp::Point>

	first_point_on_screen(PointOfInterestKind kind) const;
	SDL2pp::Point units_on_screen(const SDL2pp::Rect &map,
				      const math::Coordinate &units) const;
	std::optional<SDL2pp::Point> stand_in_on_screen(uint16_t map_id) const;

    public:
	WorldMapLayout();

	void update(const std::vector<MapInfo> &new_maps,
		    const std::vector<PointOfInterest> &new_points,
		    const SDL2pp::Point &screen_size);

	bool ready() const;

	// Only valid if ready().
	uint16_t farm_id() const;
	uint16_t town_id() const;
	SDL2pp::Rect panel() const;
	SDL2pp::Rect farm_rect() const;
	SDL2pp::Rect town_rect() const;

	std::optional<SDL2pp::Point>
	point_on_screen(const PointOfInterest &point) const;
	std::optional<SDL2pp::Rect>
	tiles_on_screen(uint16_t map_id, const SDL2pp::Rect &tiles) const;
	std::optional<SDL2pp::Point>
	player_on_screen(const PlayerLocation &location) const;

	~WorldMapLayout() = default;
};

#endif // __WORLD_MAP_LAYOUT_H__
