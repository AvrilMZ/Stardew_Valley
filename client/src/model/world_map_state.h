#ifndef __WORLD_MAP_STATE_H__
#define __WORLD_MAP_STATE_H__

#include <cstdint>
#include <map>
#include <vector>

#include "client/src/model/map_state.h"
#include "common/protocol/server/message/dto/map_element_tile.h"
#include "common/protocol/server/message/dto/map_info_dto.h"
#include "common/protocol/server/message/dto/map_player_location_dto.h"
#include "common/protocol/server/message/dto/map_point_dto.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"

// The map of the whole world, while the player has it open: the points of interest
// and where every player is.
class WorldMapState {
    private:
	using MapInfo = Protocol::Server::Message::DTO::MapInfo;
	using PointOfInterest = Protocol::Server::Message::DTO::PointOfInterest;
	using PlayerLocation = Protocol::Server::Message::DTO::PlayerLocation;
	using MapTile = Protocol::Server::Message::DTO::MapTile;
	using MapElementTile = Protocol::Server::Message::DTO::MapElementTile;

	bool opened;
	std::vector<MapInfo> maps;
	std::vector<PointOfInterest> points;
	std::vector<PlayerLocation> locations;
	std::map<uint16_t, MapState> previews;

	WorldMapState(const WorldMapState &) = delete;
	WorldMapState &operator=(const WorldMapState &) = delete;

    public:
	WorldMapState();

	bool is_open() const;
	void open();
	void close();

	// Sent once each time the map is opened.
	void set_overview(const std::vector<MapInfo> &new_maps,
			  const std::vector<PointOfInterest> &new_points);
	// Sent after the overview, one per drawn map.
	void set_preview(uint16_t map_id, uint32_t width, uint32_t height,
			 const std::vector<MapTile> &tiles,
			 const std::vector<MapTile> &overlays,
			 const std::vector<MapElementTile> &elements);
	// Sent every tick while the map is open.
	void set_locations(const std::vector<PlayerLocation> &new_locations);

	const std::vector<MapInfo> &get_maps() const;
	const std::vector<PointOfInterest> &get_points() const;
	const std::vector<PlayerLocation> &get_locations() const;

	bool has_preview(uint16_t map_id) const;
	const MapState &preview_of(uint16_t map_id) const;
	const std::map<uint16_t, MapState> &get_previews() const;

	bool previews_changed() const;
	void known_previews_change();

	~WorldMapState() = default;
};

#endif // __WORLD_MAP_STATE_H__
